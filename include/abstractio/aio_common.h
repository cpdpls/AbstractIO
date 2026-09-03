#ifndef AIO_COMMON_H
#define AIO_COMMON_H

#include <unistd.h>
#include <stdint.h>

enum aio_driver_type_t
{
    E_AIO_DRIVER_STREAM_TYPE,
    E_AIO_DRIVER_PHYSICAL_TYPE,
    E_AIO_DRIVER_INVALID_TYPE,
};


enum aio_whence_t
{
    AIO_SET = SEEK_SET,
    AIO_END = SEEK_END,
    AIO_CUR = SEEK_CUR,
    AIO_INVALID_WHENCE,
};

struct aio_stat
{
    size_t file_size;
};

struct aio_driver_descriptor_t
{
    uint8_t *driver_name;
    uint8_t *driver_scheme;
    enum aio_driver_type_t type;
};

struct aio_drivers_list_t
{
    struct aio_driver_descriptor_t **drivers;
    uint32_t count;
};

#endif