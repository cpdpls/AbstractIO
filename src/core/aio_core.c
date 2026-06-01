#include <string.h>

#include "aio_driver.h"
#include "aio_list.h"

struct aio_driver_entry
{
    struct aio_driver *driver;
    struct aio_list node;
};

static struct aio_driver_entry drivers_list;

static struct aio_driver_entry *alloc_new_entry(void);
static void destroy_entry(struct aio_driver_entry *entry);

void AIO_BOOTSTRAP(void)
{
    __init_aio_func *p;
    AIO_Ret_t status;
    struct aio_driver_entry *entry;
    struct aio_driver_entry *next;


    /* Initialize the intrusive linked list */
    aio_list_init(&drivers_list.node);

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

    /* Call any registered init function */
    aio_list_for_each_entry_safe(entry, next, &drivers_list.node, node)
    {
        /* If Registered */
        if (entry->driver->init)
        {
            status = entry->driver->init();
            if (status != AIO_SUCCESS)
            {
                fprintf(stderr, "AIO BOOTSTRAP ERROR : Call to registered init function (%p) "
                                "of driver \"%s\" returned (%d) --> %s || Unregistering driver !\n",
                                &entry->driver->init, entry->driver->driver_name, status, aiostrerror(status));
                
                aio_list_delete(&entry->node);
                destroy_entry(entry);
            }

        }
    }
}

void AIO_EXIT(void)
{
    struct aio_driver_entry *entry;

    aio_list_for_each_entry(entry, &drivers_list.node, node)
    {
        destroy_entry(entry);
    }

}

AIO_Ret_t aio_core_add_driver_entry(struct aio_driver *driver)
{
    struct aio_driver_entry *entry;

    entry = alloc_new_entry();

    if (entry == NULL)
    {
        return AIO_ALLOC_FAIL;
    }

    entry->driver = driver;

    aio_list_insert(&entry->node, &drivers_list.node);

    return AIO_SUCCESS;
}

struct aio_driver_entry* aio_core_check_scheme_already_existing(struct aio_driver *driver)
{
    struct aio_driver_entry *entry;
    size_t most_lengthy_name;
    size_t entry_name_size;

    /* Check if the driver is already registered somewhere */
    aio_list_for_each_entry(entry, &drivers_list.node, node)
    {
        most_lengthy_name = strlen(entry->driver->scheme);

        if ((entry_name_size = strlen(driver->scheme)) > most_lengthy_name)
        {
            most_lengthy_name = entry_name_size;
        }

        if (strncmp(entry->driver->scheme, driver->scheme, most_lengthy_name) == 0)
        {
            return entry;
        }
    }

    return NULL;

}
static struct aio_driver_entry *alloc_new_entry(void)
{
    struct aio_driver_entry *entry;

    entry = (struct aio_driver_entry*)malloc(sizeof(struct aio_driver_entry));
    
    if (entry == NULL)
        return NULL;
    
    entry->driver = NULL;
    entry->node.next = NULL;
    entry->node.prev = NULL;

    return entry;

}

static void destroy_entry(struct aio_driver_entry *entry)
{
    if (entry != NULL)
    {
        entry->node.next = NULL;
        entry->node.prev = NULL;

        free(entry);
    }
}