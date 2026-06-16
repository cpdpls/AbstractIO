#ifndef __AIO_DRIVER_INT_H__
#define __AIO_DRIVER_INT_H__

#include "aio_list.h"
#include "aio_core.h"

struct aio_driver_entry
{
    struct aio_driver *driver;
    struct aio_list node;
    struct aio_fs_entry entries;
};

extern struct aio_driver_entry drivers_list;

AIO_Ret_t aio_driver_add_driver_entry(struct aio_driver *driver);
struct aio_driver_entry* aio_driver_check_scheme_already_existing(struct aio_driver *driver);

struct aio_driver_entry *alloc_new_drvr_entry(void);
void destroy_driver_entry(struct aio_driver_entry *entry);
#endif