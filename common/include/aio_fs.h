#ifndef __AIO_FS_H__
#define __AIO_FS_H__

#include "aio_errno.h"

struct aio_fs
{
    char *logical_path;
    size_t file_size;
    void *private;
    size_t prive_size;
    
    struct aio_fs *next;
    struct aio_fs *prev;
};

struct aio_fs *aio_fs_alloc_empty(void);
void aio_fs_unalloc(struct aio_fs **fs);
struct aio_fs *aio_fs_find_fs(struct aio_fs *head, struct aio_fs *fs);
AIO_Ret_t aio_fs_add(struct aio_fs *head, struct aio_fs *fs);
AIO_Ret_t aio_fs_remove(struct aio_fs **head, struct aio_fs *fs);
void aio_fs_destroy(struct aio_fs **head);
#endif