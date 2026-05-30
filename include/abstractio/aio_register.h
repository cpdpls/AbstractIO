#ifndef __AIO_REG_H__
#define __AIO_REG_H__

#include "stdio.h"
#include <sys/types.h>
#include "aio_errno.h"

#define STR(x) #x
#define TO_STRING(x) STR(x)

typedef AIO_Ret_t (*__init_aio_func)(void);
#define AIO_BOOTSTRAP aio_drivers_init

/* Custom sections declaration on MacOS platform */
#ifdef __APPLE__

/* Actual pointers used to call each registered fs driver */
extern uint8_t start_aio_init __asm("section$start$__DATA$__aio_init");
extern uint8_t stop_aio_init  __asm("section$end$__DATA$__aio_init");

#define AIO_DRIVER(fn) \
static AIO_Ret_t (*__aio_init_##fn)(void) \
    __attribute__((used, section("__DATA,__aio_init"))) = (fn)


/* Custom sections declaration on Linux platform */
#else

/* Actual pointers used to call each registered fs driver */
#define AIO_REGISTER_DRIVER(__driver__) \
    static AIO_Ret_t __aio_bootstrap_##__driver__##_driver(void) \
    { \
        AIO_Ret_t status; \
        status = aio_driver_register(&(__driver__)); \
        if (status != AIO_SUCCESS) \
        { \
            fprintf(stderr, "AIO BOOTSTRAP ERROR : Call to bootstrap \"%s (%p)\" "    \
                            "of driver \"%s\" returned (%d) --> %s "            \
                            "-- Driver not loaded !\n",                          \
                    TO_STRING(__aio_bootstrap_##__driver__##_driver),                \
                    (void*)&(__aio_bootstrap_##__driver__##_driver),                   \
                    (__driver__).driver_name, status, aiostrerror(status)); \
        }\
        return status; \
    } __attribute__((used, section("aio_init"))) \
    static AIO_Ret_t (*__aio_bootstrap_##__driver__##_driver_ptr)(void) \
    __attribute__((used, section("aio_init"))) = __aio_bootstrap_##__driver__##_driver

extern __init_aio_func __start_aio_init;
extern __init_aio_func __stop_aio_init;

#define aio_register_init_driver(__init_driver) \
    AIO_FS_DRIVER_INIT(__init_driver)

#endif

typedef struct aio_fs aio_fs;

struct aio_ops
{
    AIO_Ret_t (*open)(aio_fs *, const char *path);
    AIO_Ret_t (*close)(aio_fs * fs);
    AIO_Ret_t (*read)(aio_fs * fs, size_t len, size_t *bytes_read, void *buf);
};

struct aio_driver
{
    const char *driver_name;
    const char *scheme;
    struct aio_ops ops;
    void (*init)(void);
    void (*exit)(void);
};

AIO_Ret_t aio_driver_register(struct aio_driver *dev_driver);
void aio_drivers_init(void);

void aio_unregister(struct aio_driver *dev_driver);
void aio_unregister_all(void);
#endif