#ifndef __AIO_ERRNO_H__
#define __AIO_ERRNO_H__

typedef enum {
    AIO_SUCCESS,
    AIO_ALLOC_FAIL,
    AIO_BAD_INPUT_PTR,
    AIO_INVALID_REGISTER,
    AIO_BACKEND_ALREADY_REGISTERED,
    AIO_BACKEND_EMPTY,
    AIO_INVALID_BACKEND,
    AIO_FS_NOT_FOUND,
    AIO_LAST,
}AIO_Ret_t;

char *aiostrerror(AIO_Ret_t aio_error);
#endif