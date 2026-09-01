#include "aio_driver.h"
#include <stdio.h>

static AIO_Ret_t file_init(void);
static AIO_Ret_t file_open(struct aio_fs *fs, const char *path);
static AIO_Ret_t file_close(struct aio_fs *fs);
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf);
static AIO_Ret_t file_exit(void);

static struct aio_driver tester = 
{
    .driver_name = "TCP driver",
    .scheme = "TCP",
    .type = E_AIO_DRIVER_STREAM_TYPE,
    .init = file_init,
    .open = file_open,
    .exit = file_exit,
    .ops = {
        .close = file_close,
        .read = file_read,
    }
};

static AIO_Ret_t file_open(struct aio_fs *fs, const char *path)
{
    printf("TCP DRIVER : Call to OPEN \n");
    return AIO_SUCCESS;
}
static AIO_Ret_t file_init(void)
{
    printf("TCP DRIVER : Call to init !\n");
    return AIO_SUCCESS;
}

static AIO_Ret_t file_close(struct aio_fs *fs)
{
     printf("TCP DRIVER : Call to CLOSE \n");

}
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf)
{
     printf("TCP DRIVER : Call to READ \n");

}

static AIO_Ret_t file_exit(void)
{
     printf("TCP DRIVER : Call to EXIT \n");

}
AIO_REGISTER_DRIVER(tester);
