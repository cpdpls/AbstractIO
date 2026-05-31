#include "aio_register.h"
#include <stdio.h>

static void file_init(void);
static AIO_Ret_t file_open(struct aio_fs *fs, const char *path);
static AIO_Ret_t file_close(struct aio_fs *fs);
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf);

static struct aio_driver tester = 
{
    .driver_name = "TCP driver",
    .scheme = "TCP",
    .init = file_init,
    .open = file_open,
    .ops = {
        .close = file_close,
        .read = file_read,
    }
};

static AIO_Ret_t file_open(struct aio_fs *fs, const char *path)
{
    printf("Call to TCP \n");

}
static void file_init(void)
{

}

static AIO_Ret_t file_close(struct aio_fs *fs)
{

}
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf)
{

}
AIO_REGISTER_DRIVER(tester);