#include <stdlib.h>
#include <string.h>
#include "aio_errno.h"

AIO_Ret_t aio_utils_extract_scheme(const char *path, char **scheme, int *scheme_length)
{
    const char *tmp;

    if (path == NULL || scheme == NULL)
        return AIO_BAD_INPUT_PTR;
    
    tmp = strchr(path, ':');

    if (tmp == NULL)
        return AIO_BAD_INPUT_SCHEME;

    *scheme_length = tmp - path;

    *scheme = (char*)malloc(sizeof(char)*(*scheme_length + 1));

    if (*scheme == NULL)
        return AIO_ALLOC_FAIL;

    /* Copy the scheme and null terminate it */
    strncpy(*scheme, path, *scheme_length);
    (*scheme)[*scheme_length] = '\0';

    *scheme_length += 1;

    return AIO_SUCCESS;
}