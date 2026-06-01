#ifndef __AIO_CORE_H__
#define __AIO_CORE_H__

#include "aio_errno.h"
#include "aio_driver.h"

typedef struct aio_driver_entry aio_driver_entry;

void AIO_BOOTSTRAP(void);
void AIO_EXIT(void);

AIO_Ret_t aio_core_add_driver_entry(struct aio_driver *driver);
struct aio_driver_entry* aio_core_check_scheme_already_existing(struct aio_driver *driver);
#endif
