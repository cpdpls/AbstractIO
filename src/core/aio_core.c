#include <string.h>
#include <stdlib.h>

#include "aio_register.h"
#include "aio_errno.h"
#include "aio_fs.h"

struct aio_node
{
    struct aio_driver *driver;
    struct aio_fs *file_registry;
    struct aio_node *next;
    struct aio_node *prev;
};

static struct aio_node * registered_nodes = NULL;

static struct aio_node *lookup_driver_by_scheme(const char *scheme, u_int8_t scheme_length);
static struct aio_node *lookup_driver_by_name(const char *driver_name, u_int32_t driver_name_length);
static u_int8_t get_scheme_length(const char *path);
static void node_destroy(struct aio_node **node);

AIO_Ret_t aio_driver_register(struct aio_driver *dev_driver)
{
    AIO_Ret_t status;
    struct aio_node *new_node;
    struct aio_node *first_node;

    /* Input sanitize */
    if (dev_driver == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto return_status;
    }

    /* Check for an invalid driver scheme pointer */
    if(dev_driver->scheme == NULL)
    {
        status = AIO_INVALID_REGISTER;
        goto return_status;
    }

    /* Check for an empty string scheme */
    if (*dev_driver->scheme == '\0')
    {
        status = AIO_INVALID_REGISTER;
        goto return_status;
    }
    /* Check for an already registered scheme */
    if (lookup_driver_by_name(dev_driver->driver_name, strlen(dev_driver->driver_name)))
    {
        status = AIO_BACKEND_ALREADY_REGISTERED;
        goto return_status;
    }


    /* Check for any missing function pointer */
    if (dev_driver->init == NULL || dev_driver->ops.close == NULL || dev_driver->ops.read == NULL)
    {
        status = AIO_INVALID_REGISTER;
        goto return_status;
    }
    /* Allocate a new node */
    new_node = (struct aio_node*)malloc(sizeof(struct aio_node));
    if (new_node == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto return_status;
    }


    /* Allocate an empty linked list */
    new_node->file_registry = aio_fs_alloc_empty();
    if (new_node->file_registry == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto cleanup_failure;

    }

    /* Initialize the internal node pointers */
    new_node->next = NULL;
    new_node->prev = NULL;
    new_node->driver = dev_driver;



    /* Check if this is the very first registered fs driver */
    if (registered_nodes == NULL)
    {
        registered_nodes = new_node;
        registered_nodes->next = registered_nodes;
        registered_nodes->prev = registered_nodes;
    }
    else
    {
        first_node = registered_nodes->next;
        new_node->next = first_node;
        new_node->prev = registered_nodes;
        first_node->prev = new_node;
        registered_nodes->next = new_node;
    }

    status = AIO_SUCCESS;
    goto return_status;

cleanup_failure:
    node_destroy(&new_node);

return_status:
    return status;

}

void aio_unregister(struct aio_driver *dev_driver)
{
    struct aio_node *tmp_node;

    tmp_node = registered_nodes;

    if (tmp_node != NULL)
    {
        do
        {
            /* Node found ! Just remove it */
            if (strcmp(dev_driver->scheme, tmp_node->driver->scheme) == 0)
            {
                /* Remove the pointer from the linked list */
                tmp_node->next->prev = tmp_node->prev;
                tmp_node->prev->next = tmp_node->next;
                
                /* If we are removing the first entry in the linked list, assign the 
                    Global pointer to the next entry 
                */
                if (tmp_node == registered_nodes)
                {
                    registered_nodes = tmp_node->next;
                }
                /* Destroy the node from the memory */
                node_destroy(&tmp_node);
                break;
            }

            tmp_node = tmp_node->next;
        } while (tmp_node != registered_nodes);
        

    }
}

void trace_io_fs_unregister_all(void)
{
    struct aio_node *tmp_node;
    struct aio_node *next_node;

    if (registered_nodes != NULL)
    {
        tmp_node = registered_nodes;
        do
        {
            next_node = tmp_node->next;
            node_destroy(&tmp_node);
            tmp_node = next_node;
        }while(tmp_node != registered_nodes);

        registered_nodes = NULL;
    }
}

AIO_Ret_t aio_open(struct aio_fs **file, const char *path)
{
    const char *logical_path;
    struct aio_node *found_node;
    struct aio_fs *tmp_fs;
    AIO_Ret_t driver_status;
    AIO_Ret_t status;
    u_int8_t scheme_size;

    if (file == NULL || path == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto return_status;
    }

    scheme_size = get_scheme_length(path);

    if (scheme_size == 0)
    {
        status = AIO_INVALID_BACKEND;
        goto return_status;
    }

    logical_path = path + (scheme_size +1);
    found_node = lookup_driver_by_scheme(path, scheme_size);

    if(found_node == NULL)
    {
        status = AIO_INVALID_BACKEND;
        goto return_status;
    }

    tmp_fs = aio_fs_alloc_empty();
    if (tmp_fs == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto return_status;
    }

    driver_status = found_node->driver->open(tmp_fs, logical_path);
    if (driver_status != AIO_SUCCESS)
    {
        status = driver_status;
        goto cleanup_failure;

    }
    *file = tmp_fs;

    return AIO_SUCCESS;

cleanup_failure:
    aio_fs_unalloc(&tmp_fs);
return_status:
    return status;
}

void aio_drivers_init(void)
{
    __init_aio_func *p;

    /*  Loop over the whole section where the bootstrap functions
        Pointers are saved.
    */
    for (p = &__start_aio_init; p < &__stop_aio_init; ++p)
    {
        if (p)
        {
            /* Call every saved function pointers */
            (*p)();
        
        }
    }
}

static void node_destroy(struct aio_node **node)
{
    if (node != NULL)
    {
        if (*node != NULL)
        {
            if ((*node)->driver->scheme != NULL)
            {
                (*node)->driver->scheme = NULL;
            }
            (*node)->next = NULL;
            (*node)->prev = NULL;
            (*node)->driver = NULL;

            free(*node);
            *node = NULL;
        }
    }
}
static u_int8_t get_scheme_length(const char *path)
{
    const char *logical_path_offset;

    logical_path_offset = strchr(path, ':');
    if (logical_path_offset == NULL)
        return 0;

    if ((logical_path_offset - path) > __UINT8_MAX__)
        return 0;

    return (logical_path_offset - path);

}
static struct aio_node *lookup_driver_by_scheme(const char *scheme, u_int8_t scheme_length)
{
    struct aio_node *tmp_node;
    u_int32_t biggest_name_length;
    
    if (scheme == NULL || registered_nodes == NULL)
        return NULL;

    tmp_node = registered_nodes;

    do
    {
        /* We are using strncmp, meaning that we need to figure out which current driver
            Name is the biggest in order to avoid false comparaison
        */
        biggest_name_length = strlen(tmp_node->driver->driver_name);

        if (scheme_length > biggest_name_length)
        {
            biggest_name_length = scheme_length;
        }


        if (strncmp(tmp_node->driver->scheme, scheme, biggest_name_length) == 0)
        {
            return tmp_node;
        }
        tmp_node = tmp_node->next;
    }while (tmp_node != registered_nodes);

    return NULL;
}

static struct aio_node *lookup_driver_by_name(const char *driver_name, u_int32_t driver_name_length)
{
    struct aio_node *tmp_node;
    u_int32_t biggest_name_length;

    if (driver_name == NULL || registered_nodes == NULL)
        return NULL;
    
    tmp_node = registered_nodes;

    do
    {
        /* We are using strncmp, meaning that we need to figure out which current driver
            Name is the biggest in order to avoid false comparaison
        */
        biggest_name_length = strlen(tmp_node->driver->driver_name);

        if (driver_name_length > biggest_name_length)
        {
            biggest_name_length = driver_name_length;
        }

        if (strncmp(tmp_node->driver->driver_name, driver_name, biggest_name_length) == 0)
        {
            return tmp_node;
        }
        tmp_node = tmp_node->next;
    }while (tmp_node != registered_nodes);

    return NULL;
}