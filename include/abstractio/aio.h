#ifndef __AIO_H__
#define __AIO_H__


#include "aio_errno.h"
#include "aio_common.h"

/* Forward declaration */
typedef struct aio_fs aio_fs;

extern void AIO_BOOTSTRAP(void);
extern void AIO_EXIT(void);

AIO_Ret_t aio_open(const char *path, struct aio_fs **fs);
AIO_Ret_t aio_close(struct aio_fs *fs);
AIO_Ret_t aio_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buffer);
AIO_Ret_t aio_tell(struct aio_fs *fs, size_t *curr_offset);
AIO_Ret_t aio_seek(struct aio_fs *fs, size_t offset, enum aio_whence_t whence);
AIO_Ret_t aio_stat(struct aio_fs *fs, struct aio_stat *stat);

AIO_Ret_t aio_getSchemes(struct aio_schemes_list_t **schemes);
void aio_destroySchemes(struct aio_schemes_list_t **schemes);

AIO_Ret_t aio_schemeToDriverDescriptor(const char *scheme_name, struct aio_driver_descriptor_t **descriptor);
void aio_destroyDriverDescriptor(struct aio_driver_descriptor_t **descriptor);
#endif
