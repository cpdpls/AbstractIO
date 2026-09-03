#ifndef __AIO_UTILS_H__
#define __AIO_UTILS_H__

#include "aio_errno.h"

/* Forward declaration */
typedef struct aio_fs aio_fs;

AIO_Ret_t AIO_CheckExistingScheme(const char *scheme);
AIO_Ret_t AIO_CheckExistingSchemeFromPath(const char *full_path, size_t *scheme_length);

AIO_Ret_t AIO_getSchemeType(struct aio_fs *fs, enum aio_driver_type_t *type);
#endif