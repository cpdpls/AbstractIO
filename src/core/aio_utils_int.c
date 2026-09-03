#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "aio_utils_int.h"
#include "aio_driver_int.h"

AIO_Ret_t aio_utils_extract_scheme(const char *path, char **scheme, size_t *scheme_length)
{
    const char *tmp;

    if (path == NULL || scheme == NULL)
        return AIO_BAD_INPUT_PTR;
    
    tmp = strchr(path, ':');

    if (tmp == NULL)
        return AIO_BAD_INPUT_SCHEME;

    *scheme_length = tmp - path;

    *scheme = (char*)malloc(sizeof(char)*(*scheme_length + 1));

    if (*scheme == NULL)
        return AIO_ALLOC_FAIL;

    /* Copy the scheme and null terminate it */
    strncpy(*scheme, path, *scheme_length);
    (*scheme)[*scheme_length] = '\0';

    *scheme_length += 1;

    return AIO_SUCCESS;
}

AIO_Ret_t aio_check_existing_scheme(const char *scheme, struct aio_driver_entry **drvr_entry)
{
    struct aio_driver_entry *temp_drvr;
    AIO_Ret_t status;

    status = AIO_INVALID_BACKEND;

    /* No need to cleanup as allocation either succeeds or fails */
    /* Loop to search for the requested driver scheme */
    aio_list_for_each_entry(temp_drvr, &drivers_list.node, node)
    {
        if (strcmp(scheme, temp_drvr->driver->scheme) == 0)
        {
            status = AIO_SUCCESS;
            *drvr_entry = temp_drvr;
            break;
        }
    }

    return status;

}

AIO_Ret_t aio_check_existing_scheme_from_path(const char *full_path,  size_t *scheme_length, struct aio_driver_entry **drvr_entry)
{
    AIO_Ret_t status;
    char *scheme;
    struct aio_driver_entry *temp_drvr;

    /* Let's first extract the scheme from the requested path */
    status = aio_utils_extract_scheme(full_path, &scheme, scheme_length);
    if (status != AIO_SUCCESS)
    {
        goto handle_error;
    }


    status = aio_check_existing_scheme(scheme, &temp_drvr);
    
    if (status == AIO_SUCCESS)
    {
        *drvr_entry = temp_drvr;
    }
    
    free(scheme);
    scheme = NULL;


handle_error:
    return status;
}

AIO_Ret_t validate_fs_entry(struct aio_fs_entry *fs_entry)
{
    struct aio_fs_entry *iter_fs_entry;
    struct aio_driver_entry *iter_driver;

    /*  Since we can't trust the user with it's provided fs pointer, we can't dereference
        fs_entry at this point. The alternative here is to loop over the registered drivers 
        and compare this pointer with their entries respectively
    */

    aio_list_for_each_entry(iter_driver, &drivers_list.node, node)
    {
        aio_list_for_each_entry(iter_fs_entry, &iter_driver->entries.node, node)
        {
            if (fs_entry == iter_fs_entry)
                return AIO_SUCCESS;
        }
    }

    return AIO_FS_NOT_FOUND;
}