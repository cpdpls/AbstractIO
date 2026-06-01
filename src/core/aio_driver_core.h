#ifndef __AIO_DRIVER_CORE_H__
#define __AIO_DRIVER_CORE_H__

#include "aio_errno.h"
#include "aio_driver.h"

AIO_Ret_t add_driver_entry(struct aio_driver *driver);

aio_driver_core_init(void);

#endif

