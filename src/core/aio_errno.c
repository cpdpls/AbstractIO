#include "aio_errno.h"

char *aio_errno_strings[] = {
    "AIO SUCCESS",
    "AIO ALLOCATION FAILURE",
    "AIO BAD INPUT POINTER",
    "AIO INVALID REGISTERED AIO DRIVER",
    "AIO BACKEND IS ALREADY REGISTERED",
    "AIO NO BACKEND REGISTRY IS EMPTY",
    "AIO INVALID BACKEND REQUESTED",
    "AIO FS NOT FOUND",
    "TRACE UNKNOWN RETURN VAL",
};

char *aiostrerror(AIO_Ret_t aio_error)
{
    char *err_string;

    /* Check for an unknown error code */
    if(aio_error >= AIO_LAST)
        err_string = aio_errno_strings[AIO_LAST];
    /* Otherwise, assign the correct error code string */
    else
        err_string = aio_errno_strings[aio_error];

        return err_string;

}