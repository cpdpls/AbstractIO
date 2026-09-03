#ifndef __AIO_UTILS_INT_H__
#define __AIO_UTILS_INT_H__

#include "aio_errno.h"
#include "aio_driver_int.h"

AIO_Ret_t aio_utils_extract_scheme(const char *path, char **scheme, size_t *scheme_length);
AIO_Ret_t aio_check_existing_scheme(const char *scheme, struct aio_driver_entry **drvr_entry);
AIO_Ret_t aio_check_existing_scheme_from_path(const char *full_path,  size_t *scheme_length, struct aio_driver_entry **drvr_entry);
AIO_Ret_t validate_fs_entry(struct aio_fs_entry *fs_entry);
#endif