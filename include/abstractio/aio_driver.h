#ifndef __AIO_REG_H__
#define __AIO_REG_H__

#include <stdio.h>
#include <stdint.h>

#include "aio_errno.h"
#include "aio_common.h"

#define STR(x) #x
#define TO_STRING(x) STR(x)

typedef AIO_Ret_t (*__init_aio_func)(void);

/* Different platforms have different linker sections references*/
/* Custom sections declaration on MacOS platform */
#ifdef __APPLE__

    /* Actual pointers used to call each registered fs driver */
    extern __init_aio_func __start_aio_init __asm("section$start$__DATA$__aio_init");
    extern __init_aio_func __stop_aio_init  __asm("section$end$__DATA$__aio_init");

    #define AIO_BOOTSTRAP_REGISTER(__bootstrap_func__) \
    static AIO_Ret_t (*__bootstrap_func__##_driver_ptr)(void) \
    __attribute__((used, section("__DATA,__aio_init"))) = __bootstrap_func__


/* Custom sections declaration on Linux platform */
#else

    extern __init_aio_func __start_aio_init;
    extern __init_aio_func __stop_aio_init;

    #define AIO_BOOTSTRAP_REGISTER(__bootstrap_func__) \
    static AIO_Ret_t (*__bootstrap_func__##_driver_ptr)(void) \
    __attribute__((used, section("aio_init"))) = __bootstrap_func__

#endif


/* Actual pointers used to call each registered driver */
#define AIO_REGISTER_DRIVER(__driver__) \
    static AIO_Ret_t __aio_bootstrap_##__driver__##_driver(void) \
    { \
        AIO_Ret_t status; \
        status = aio_driver_register(&(__driver__)); \
        if (status != AIO_SUCCESS) \
        { \
            fprintf(stderr, "AIO BOOTSTRAP ERROR : Call to bootstrap \"%s (%p)\" "    \
                            "of driver \"%s\" returned (%d) --> %s "            \
                            "|| Driver not loaded !\n",                          \
                    TO_STRING(__aio_bootstrap_##__driver__##_driver),                \
                    (void*)&(__aio_bootstrap_##__driver__##_driver),                   \
                    (__driver__).driver_name, status, aiostrerror(status)); \
        }\
        return status; \
    }\
    AIO_BOOTSTRAP_REGISTER(__aio_bootstrap_##__driver__##_driver)

struct aio_fs
{
    struct aio_driver *driver;      /* Pointer to which driver the fs belongs to */
    void *priv;                     /* Private part to be allocated and used by the low-level driver*/
};

struct aio_ops
{
    AIO_Ret_t (*close)(struct aio_fs * fs);
    AIO_Ret_t (*read)(struct aio_fs * fs, size_t len, size_t *bytes_read, void *buf);
    AIO_Ret_t (*tell)(struct aio_fs *fs, size_t *curr_offset);
    AIO_Ret_t (*seek)(struct aio_fs *fs, size_t offset, enum aio_whence_t whence);
    AIO_Ret_t (*stat)(struct aio_fs *fs, struct aio_stat *stat);
};

struct aio_driver
{
    const char *driver_name;
    const char *scheme;
    enum aio_driver_type_t type;
    AIO_Ret_t (*open)(struct aio_fs *fs, const char *path);
    struct aio_ops ops;
    AIO_Ret_t (*init)(void);
    AIO_Ret_t (*exit)(void);
};

AIO_Ret_t aio_driver_register(struct aio_driver *driver);
AIO_Ret_t aio_getDriversList(struct aio_drivers_list_t **drivers);
void aio_destroyDriversList(struct aio_drivers_list_t **drivers);
#endif
 