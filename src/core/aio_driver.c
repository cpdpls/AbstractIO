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

AIO_Ret_t aio_getSchemes(struct aio_schemes_list_t **schemes)
{
    AIO_Ret_t status;
    struct aio_driver_entry *iter_driver;
    struct aio_driver *drv;
    uint32_t i;

    if (schemes == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto handle_exit;
    }
    
    *schemes = (struct aio_schemes_list_t*)malloc(sizeof(struct aio_schemes_list_t));

    if (schemes == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto handle_exit;
    }

    (*schemes)->count = driverCount;
    (*schemes)->schemes = (uint8_t**)malloc(sizeof(uint8_t*)*driverCount);

    if ((*schemes)->schemes == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto alloc_cleanup;
    }

    i = 0;

    aio_list_for_each_entry(iter_driver, &drivers_list.node, node)
    {
        drv = iter_driver->driver;
        (*schemes)->schemes[i] = (uint8_t*)malloc(sizeof(uint8_t) *(strlen(drv->scheme) + 1));
        if ((*schemes)->schemes[i] == NULL)
        {
            status = AIO_ALLOC_FAIL;
            goto alloc_cleanup;
        }
        memcpy((*schemes)->schemes[i], drv->scheme, strlen(drv->scheme) + 1);
        i++;
    }

    status = AIO_SUCCESS;
    goto handle_exit;


alloc_cleanup:
    aio_destroySchemes(schemes);

handle_exit:
    return status;
}

void aio_destroySchemes(struct aio_schemes_list_t **schemes)
{
    uint32_t i;

    if (schemes != NULL)
    {
        if (*schemes != NULL)
        {
            if ((*schemes)->schemes != NULL)
            {
                for (i = 0 ; i < (*schemes)->count; i++)
                {
                    if ((*schemes)->schemes[i] != NULL)
                    {
                        free((*schemes)->schemes[i]);
                        (*schemes)->schemes[i] = NULL;
                    }
                }
    
                free((*schemes)->schemes);
                (*schemes)->schemes = NULL;
            }

            free(*schemes);
            *schemes = NULL;
        }
    }

}
AIO_Ret_t aio_schemeToDriverDescriptor(const char *scheme_name, struct aio_driver_descriptor_t **descriptor)
{
    AIO_Ret_t status;
    struct aio_driver_entry *iter_driver;
    struct aio_driver *drv;

    if (scheme_name == NULL || descriptor == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto handle_exit;
    }
    

    aio_list_for_each_entry(iter_driver, &drivers_list.node, node)
    {
        drv = iter_driver->driver;
        
        if (strcmp(drv->scheme, scheme_name) == 0)
        {
            *descriptor = (struct aio_driver_descriptor_t*)malloc(sizeof(struct aio_driver_descriptor_t));
            if (*descriptor == NULL)
            {
                status = AIO_BAD_INPUT_PTR;
                goto handle_exit;
            }

            (*descriptor)->driver_name = (uint8_t*)malloc(sizeof(uint8_t)*(strlen(drv->driver_name) + 1));
            if ((*descriptor)->driver_name == NULL)
            {
                status = AIO_ALLOC_FAIL;
                goto alloc_cleanup;
            }

            (*descriptor)->driver_scheme = (uint8_t*)malloc(sizeof(uint8_t)*(strlen(drv->scheme) + 1));
            if ((*descriptor)->driver_scheme == NULL)
            {
                status = AIO_ALLOC_FAIL;
                goto alloc_cleanup;
            }

            memcpy((*descriptor)->driver_name, drv->driver_name, strlen(drv->driver_name) + 1);
            memcpy((*descriptor)->driver_scheme, drv->scheme, strlen(drv->scheme) + 1);
            (*descriptor)->type = drv->type;

            status = AIO_SUCCESS;
            goto handle_exit;
        }

    }


alloc_cleanup:

handle_exit:

    return status;

}
void aio_destroyDriverDescriptor(struct aio_driver_descriptor_t **descriptor)
{
    if (descriptor != NULL)
    {
        if (*descriptor != NULL)
        {
            if ((*descriptor)->driver_name != NULL)
            {
                free((*descriptor)->driver_name);
                (*descriptor)->driver_name = NULL;
            }

            if ((*descriptor)->driver_scheme != NULL)
            {
                free((*descriptor)->driver_scheme);
                (*descriptor)->driver_scheme = NULL;
            }

            free(*descriptor);
            *descriptor = NULL;
        }
    }
}