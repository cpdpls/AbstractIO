#include <string.h>
#include <stdlib.h>

#include "aio_register.h"
#include "aio_errno.h"

struct aio_node
{
    struct aio_driver *driver;
    struct aio_node *next;
    struct aio_node *prev;
};

static struct aio_node * registered_nodes = NULL;
static void node_destroy(struct aio_node **node);

void trace_io_fs_init(void)
{
    
}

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

    /* Check for any missing function pointer */
    if (dev_driver->exit == NULL || dev_driver->init == NULL ||
        dev_driver->ops.close == NULL || dev_driver->ops.open == NULL ||
        dev_driver->ops.read == NULL)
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

void aio_drivers_init(void)
{
    __init_aio_func *p;

    for (p = &__start_aio_init; p < &__stop_aio_init; ++p)
    {
        if (p)
        {
            (*p)();
        
        }
    }
}