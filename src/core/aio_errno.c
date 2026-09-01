#include "aio_errno.h"

char *aio_errno_strings[] = {
    "AIO SUCCESS",
    "AIO ALLOCATION FAILURE",
    "AIO BAD INPUT POINTER",
    "AIO BAD INPUT SCHEME PASSED",
    "AIO INVALID REGISTERED AIO DRIVER",
    "AIO INVALID REGISTERED AIO DRIVER TYPE",
    "AIO BACKEND IS ALREADY REGISTERED",
    "AIO INVALID REGISTERED OPS FUNCTIONS",
    "AIO BACKEND REGISTRY IS EMPTY",
    "AIO INVALID BACKEND REQUESTED",
    "AIO FS NOT FOUND",
    "AIO FILE OPEN DOES NOT EXISTS",
    "AIO READ FILE FAILURE",
    "AIO READ END_OF_FILE REACHED",
    "AIO TELL ERROR",
    "AIO SEEK ERROR",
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
