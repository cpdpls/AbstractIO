#ifndef __AIO_CORE_H__
#define __AIO_CORE_H__

#include "aio_errno.h"
#include "aio_driver.h"
#include "aio_list.h"

struct aio_fs_entry
{
    struct aio_fs entry;
    uint64_t total_bytes_r;         /* Holds a byte read counter */
    uint64_t total_bytes_w;         /* Holds a byte written counter */
    struct aio_list node;

};
#endif