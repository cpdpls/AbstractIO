#include "aio_register.h"
#include <stdio.h>

static struct aio_driver tester = 
{
    .driver_name = "File driver",
    
};
AIO_REGISTER_DRIVER(tester);