#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "aio_driver.h"
#include "aio_errno.h"
#include "aio_list.h"

struct aio_driver_entry
{
    struct aio_driver *driver;
    struct aio_list node;
};

static struct aio_driver_entry drivers_list;

static struct aio_driver_entry* check_scheme_already_existing(struct aio_driver *driver);
static AIO_Ret_t add_driver_entry(struct aio_driver *driver);
static struct aio_driver_entry *alloc_new_entry(void);
static void *destroy_entry(struct aio_driver_entry *entry);


AIO_Ret_t aio_driver_register(struct aio_driver *driver)
{
    AIO_Ret_t status;
    struct aio_driver_entry *existing;

    /* Input sanitize */
    if (driver == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    /* Check for an invalid driver scheme pointer */
    if(driver->scheme == NULL)
    {
        return AIO_INVALID_REGISTER;
    }

    /* Check for an empty string scheme */
    if (*driver->scheme == '\0')
    {
        return AIO_INVALID_REGISTER;
    }

    /* Check for any missing function pointer */
    if (driver->open == NULL || driver->exit == NULL ||
        driver->ops.close == NULL || driver->ops.read == NULL )
    {
        return AIO_INVALID_REGISTER;
    }

    /* Check if a the scheme has already been registered */
    existing = check_scheme_already_existing(driver);

    if (existing != NULL)
    {
        return AIO_BACKEND_ALREADY_REGISTERED;
    }

    status = add_driver_entry(driver);

    if (status != AIO_SUCCESS)
    {
        return AIO_ALLOC_FAIL;        
    }

    return AIO_SUCCESS;

}

void aio_drivers_init(void)
{
    __init_aio_func *p;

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
}

static AIO_Ret_t add_driver_entry(struct aio_driver *driver)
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

static struct aio_driver_entry* check_scheme_already_existing(struct aio_driver *driver)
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

static void *destroy_entry(struct aio_driver_entry *entry)
{
    if (entry != NULL)
    {
        entry->node.next = NULL;
        entry->node.prev = NULL;

        free(entry);
    }
}