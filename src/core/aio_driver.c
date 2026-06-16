#include <string.h>

#include "aio_driver.h"
#include "aio_errno.h"
#include "aio_list.h"
#include "aio_driver_int.h"

struct aio_driver_entry drivers_list;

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
        driver->ops.close == NULL || driver->ops.read == NULL ||
        driver->ops.seek == NULL || driver->ops.stat == NULL || driver->ops.tell == NULL)
    {
        return AIO_INVALID_REGISTER;
    }

    /* Check if a the scheme has already been registered */
    existing = aio_driver_check_scheme_already_existing(driver);

    if (existing != NULL)
    {
        return AIO_BACKEND_ALREADY_REGISTERED;
    }

    status = aio_driver_add_driver_entry(driver);

    if (status != AIO_SUCCESS)
    {
        return AIO_ALLOC_FAIL;
    }

    return AIO_SUCCESS;

}

AIO_Ret_t aio_driver_add_driver_entry(struct aio_driver *driver)
{
    struct aio_driver_entry *entry;

    entry = alloc_new_drvr_entry();

    if (entry == NULL)
    {
        return AIO_ALLOC_FAIL;
    }

    entry->driver = driver;

    aio_list_insert(&entry->node, &drivers_list.node);

    return AIO_SUCCESS;
}

struct aio_driver_entry* aio_driver_check_scheme_already_existing(struct aio_driver *driver)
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
struct aio_driver_entry *alloc_new_drvr_entry(void)
{
    struct aio_driver_entry *entry;

    entry = (struct aio_driver_entry*)malloc(sizeof(struct aio_driver_entry));
    
    if (entry == NULL)
        return NULL;
    
    entry->driver = NULL;
    entry->node.next = NULL;
    entry->node.prev = NULL;
    
    /* Init the intrusive linked lists */
    aio_list_init(&entry->node);
    aio_list_init(&entry->entries.node);

    return entry;

}

void destroy_driver_entry(struct aio_driver_entry *entry)
{
    if (entry != NULL)
    {
        entry->node.next = NULL;
        entry->node.prev = NULL;

        free(entry);
    }
}