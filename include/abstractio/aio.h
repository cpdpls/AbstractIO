#ifndef __AIO_H__
#define __AIO_H__

#include "aio_errno.h"

#define AIO_BOOTSTRAP aio_drivers_init

extern void aio_drivers_init(void);
typedef struct aio_fs aio_fs;

AIO_Ret_t aio_open(aio_fs **file, const char *path);

#endif