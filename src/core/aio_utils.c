#include "aio_errno.h"
#include "aio_driver_int.h"
#include "aio_utils_int.h"
#include "aio_list.h"

AIO_Ret_t AIO_CheckExistingScheme(const char *scheme)
{
    struct aio_driver_entry *drvr_entry;

    if (scheme == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    return aio_check_existing_scheme(scheme, &drvr_entry);

}
AIO_Ret_t AIO_CheckExistingSchemeFromPath(const char *full_path, size_t *scheme_length)
{
    struct aio_driver_entry *drvr_entry;

    if (full_path == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    return aio_check_existing_scheme_from_path(full_path, scheme_length, &drvr_entry);
}

AIO_Ret_t AIO_getSchemeType(struct aio_fs *fs, enum aio_driver_type_t *type)
{
    struct aio_fs_entry *fs_entry;

    if (fs == NULL || type == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);


    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;

    
    *type = fs_entry->entry.driver->type;

    return AIO_SUCCESS;
    
}