#include "aio_register.h"
#include <stdio.h>

static struct aio_driver test;
AIO_REGISTER_DRIVER(test);