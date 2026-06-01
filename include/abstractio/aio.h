#ifndef __AIO_H__
#define __AIO_H__

#include "aio_errno.h"


extern void AIO_BOOTSTRAP(void);
extern void AIO_EXIT(void);
typedef struct aio_fs aio_fs;

AIO_Ret_t aio_open(aio_fs **file, const char *path);

#endif