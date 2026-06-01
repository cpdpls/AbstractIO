#include "aio_driver.h"
#include "aio_errno.h"
#include "aio_list.h"
#include "aio_core.h"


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
    existing = aio_core_check_scheme_already_existing(driver);

    if (existing != NULL)
    {
        return AIO_BACKEND_ALREADY_REGISTERED;
    }

    status = aio_core_add_driver_entry(driver);

    if (status != AIO_SUCCESS)
    {
        return AIO_ALLOC_FAIL;        
    }

    return AIO_SUCCESS;

}