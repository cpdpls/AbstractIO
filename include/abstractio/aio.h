#ifndef __AIO_H__
#define __AIO_H__

#include "aio_errno.h"

typedef struct aio_fs aio_fs;

enum aio_whence_t
{
    AIO_SET = SEEK_SET,
    AIO_END = SEEK_END,
    AIO_CUR = SEEK_CUR,
    AIO_INVALID_WHENCE,
};

struct aio_stat
{
    size_t file_size;

};

extern void AIO_BOOTSTRAP(void);
extern void AIO_EXIT(void);

AIO_Ret_t aio_open(const char *path, struct aio_fs **fs);
AIO_Ret_t aio_close(struct aio_fs *fs);
AIO_Ret_t aio_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buffer);
AIO_Ret_t aio_tell(struct aio_fs *fs, size_t *curr_offset);
AIO_Ret_t aio_seek(struct aio_fs *fs, size_t offset, enum aio_whence_t whence);
AIO_Ret_t aio_stat(struct aio_fs *fs, struct aio_stat *stat);

#endif