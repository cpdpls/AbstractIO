#include <string.h>

#include "aio_driver.h"
#include "aio_errno.h"
#include "aio_list.h"
#include "aio_driver_int.h"
#include "aio.h"

struct aio_driver_entry drivers_list;
static uint32_t driverCount = 0;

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
	 return AIO_INVALID_REGISTER_TYPE;
    }

    if (driver->type >= E_AIO_DRIVER_INVALID_TYPE)
    {
	 return AIO_INVALID_REGISTER_TYPE;
    }

    /* Check for an empty string scheme */
    if (*driver->scheme == '\0')
    {
        return AIO_INVALID_REGISTER;
    }

    if (driver->type == E_AIO_DRIVER_PHYSICAL_TYPE)
    {
        /* Check for any missing function pointer */
        if (driver->open == NULL || driver->exit == NULL ||
            driver->ops.close == NULL || driver->ops.read == NULL ||
            driver->ops.seek == NULL || driver->ops.stat == NULL || driver->ops.tell == NULL)
        {
            return AIO_INVALID_REGISTERED_OPS;
        }
    }
    else if (driver->type == E_AIO_DRIVER_STREAM_TYPE)
    {
        /* Check for any missing function pointer */
        if (driver->open == NULL || driver->exit == NULL ||
            driver->ops.close == NULL || driver->ops.read == NULL)
        {
            return AIO_INVALID_REGISTERED_OPS;
        }
    }
    else
    {
        /* Should never happen due to previous checks, but oh well */
        return AIO_INVALID_REGISTER_TYPE;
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

    /* Registration successfull, increment the counter */
    driverCount++;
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

AIO_Ret_t aio_getDriversList(struct aio_drivers_list_t **drivers)
{
    AIO_Ret_t status;
    struct aio_driver_entry *iter_driver;
    struct aio_driver *drv;
    uint32_t i;

    if (drivers == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto handle_exit;
    }
    
    *drivers = (struct aio_drivers_list_t*)malloc(sizeof(struct aio_drivers_list_t));

    if (*drivers == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto handle_exit;
    }

    (*drivers)->count = driverCount;
    (*drivers)->drivers = (struct aio_driver_descriptor_t**)malloc(sizeof(struct aio_driver_descriptor_t*)*driverCount);

    if ((*drivers)->drivers == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto alloc_cleanup;
    }

    i = 0;

    aio_list_for_each_entry(iter_driver, &drivers_list.node, node)
    {
        drv = iter_driver->driver;
        (*drivers)->drivers[i] = (struct aio_driver_descriptor_t*)malloc(sizeof(struct aio_driver_descriptor_t));
        if ((*drivers)->drivers[i] == NULL)
        {
            status = AIO_ALLOC_FAIL;
            goto alloc_cleanup;
        }

        (*drivers)->drivers[i]->driver_scheme = (uint8_t*)malloc(sizeof(uint8_t) *(strlen(drv->scheme) + 1));
        if ((*drivers)->drivers[i]->driver_scheme == NULL)
        {
            status = AIO_ALLOC_FAIL;
            goto alloc_cleanup;
        }
        (*drivers)->drivers[i]->driver_name = (uint8_t*)malloc(sizeof(uint8_t) *(strlen(drv->driver_name) + 1));
        if ((*drivers)->drivers[i]->driver_name == NULL)
        {
            status = AIO_ALLOC_FAIL;
            goto alloc_cleanup;
        }
        memcpy((*drivers)->drivers[i]->driver_scheme, drv->scheme, strlen(drv->scheme) + 1);
        memcpy((*drivers)->drivers[i]->driver_name, drv->driver_name, strlen(drv->driver_name) + 1);
        (*drivers)->drivers[i]->type = drv->type;

        i++;
    }

    status = AIO_SUCCESS;
    goto handle_exit;


alloc_cleanup:
    aio_destroyDriversList(drivers);

handle_exit:
    return status;


}


void aio_destroyDriversList(struct aio_drivers_list_t **drivers)
{
    uint32_t i;

    if (drivers != NULL)
    {
        if (*drivers != NULL)
        {
            if ((*drivers)->drivers != NULL)
            {
                for (i = 0 ; i < (*drivers)->count; i++)
                {
                    if ((*drivers)->drivers[i] != NULL)
                    {
                        if ((*drivers)->drivers[i]->driver_name != NULL)
                        {
                            free((*drivers)->drivers[i]->driver_name);
                            (*drivers)->drivers[i]->driver_name = NULL;
                        }
                        if ((*drivers)->drivers[i]->driver_scheme != NULL)
                        {
                            free((*drivers)->drivers[i]->driver_scheme);
                            (*drivers)->drivers[i]->driver_scheme = NULL;
                        }

                        free((*drivers)->drivers[i]);
                        (*drivers)->drivers[i] = NULL;
                    }
                }
    
                free((*drivers)->drivers);
                (*drivers)->drivers = NULL;
            }

            free(*drivers);
            *drivers = NULL;
        }
    }

}