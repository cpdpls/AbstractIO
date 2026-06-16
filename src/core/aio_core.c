#include <string.h>

#include "aio_driver.h"
#include "aio_list.h"
#include "aio_driver_int.h"
#include "aio_utils.h"

static void destroy_fs_entry(struct aio_fs_entry **entry);
static struct aio_fs_entry *alloc_new_fs_entry(void);
static AIO_Ret_t validate_fs_entry(struct aio_fs_entry *fs_entry);

void AIO_BOOTSTRAP(void)
{
    __init_aio_func *p;
    AIO_Ret_t status;
    struct aio_driver_entry *entry;
    struct aio_driver_entry *next;


    /* Initialize the intrusive linked list */
    aio_list_init(&drivers_list.node);

    /*  Loop over the whole section where the bootstrap functions
        Pointers are saved.
    */
    for (p = &__start_aio_init; p < &__stop_aio_init; ++p)
    {
        if (p)
        {
            /* Call every saved function pointers */
            (*p)();
        
        }
    }

    /* Call any registered init function */
    aio_list_for_each_entry_safe(entry, next, &drivers_list.node, node)
    {
        /* If Registered */
        if (entry->driver->init)
        {
            status = entry->driver->init();
            if (status != AIO_SUCCESS)
            {
                fprintf(stderr, "AIO BOOTSTRAP ERROR : Call to registered init function (%p) "
                                "of driver \"%s\" returned (%d) --> %s || Unregistering driver !\n",
                                &entry->driver->init, entry->driver->driver_name, status, aiostrerror(status));
                
                aio_list_delete(&entry->node);
                destroy_driver_entry(entry);
            }

        }
    }
}

void AIO_EXIT(void)
{
    struct aio_driver_entry *drvr_entry;
    struct aio_driver_entry *drvr_next;
    struct aio_fs_entry *fs_entry;
    struct aio_fs_entry *fs_next;

    aio_list_for_each_entry_safe(drvr_entry, drvr_next, &drivers_list.node, node)
    {
        aio_list_for_each_entry_safe(fs_entry, fs_next, &drvr_entry->entries.node, node)
        {
            /* Call the closs function of the drive on the fs */
            fs_entry->entry.driver->ops.close(&fs_entry->entry);
            destroy_fs_entry(&fs_entry);
        }
        destroy_driver_entry(drvr_entry);
    }

}

AIO_Ret_t aio_open(const char *path, struct aio_fs **fs)
{
    AIO_Ret_t status;
    char *scheme;
    int scheme_length;
    struct aio_driver_entry *drvr_entry;
    struct aio_fs_entry *fs_entry;
    uint8_t found;

    found = 0;
    scheme = NULL;
    fs_entry = NULL;
    
    if (path == NULL || fs == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto return_status;
    }

    /* Let's first extract the scheme from the requested path */
    status = aio_utils_extract_scheme(path, &scheme, &scheme_length);
    if (status != AIO_SUCCESS)
    {
        /* No need to cleanup as allocation either succeeds or fails */
        goto return_status;
    }
    
    /* Loop to search for the requested driver scheme */
    aio_list_for_each_entry(drvr_entry, &drivers_list.node, node)
    {
        if (strcmp(scheme, drvr_entry->driver->scheme) == 0)
        {
            found = 1;
            break;
        }
    }

    /* Return the appropriate error if not found */
    if (!found)
    {
        status = AIO_INVALID_BACKEND;
        goto cleanup_failure;
    }
    fs_entry = alloc_new_fs_entry();
    if (fs_entry == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto cleanup_failure;
    }

    
    /* Assign the driver */
    fs_entry->entry.driver = drvr_entry->driver;

    /* Call the open function of the driver */
    status = drvr_entry->driver->open(&fs_entry->entry, path + scheme_length);

    if (status != AIO_SUCCESS)
    {
        goto cleanup_failure;
    }

    aio_list_insert(&fs_entry->node, &drvr_entry->entries.node);

    *fs = &fs_entry->entry;

    goto cleanup;

cleanup_failure:
    destroy_fs_entry(&fs_entry);

cleanup:
    if (scheme != NULL)
    {
        free(scheme);
        scheme = NULL;
    }

return_status:
    return status;
}

AIO_Ret_t aio_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buffer)
{
    struct aio_fs_entry *fs_entry;
    AIO_Ret_t status;

    if (fs == NULL || len == 0 || bytes_read == NULL || buffer == NULL)
        return AIO_BAD_INPUT_PTR;
    
    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);

    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;
    
    status = fs->driver->ops.read(fs, len, bytes_read, buffer);

    if (status != AIO_READ_FAILURE)
    {
        fs_entry->total_bytes_r += *bytes_read;
    }
    return status;
}

AIO_Ret_t aio_close(struct aio_fs *fs)
{
    struct aio_fs_entry *fs_entry;
    AIO_Ret_t status;

    if (fs == NULL)
        return AIO_BAD_INPUT_PTR;
    
    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);

    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;

    status = fs->driver->ops.close(fs);

    aio_list_delete(&fs_entry->node);
    destroy_fs_entry(&fs_entry);

    return status;
}

AIO_Ret_t aio_tell(struct aio_fs *fs, size_t *curr_offset)
{
    struct aio_fs_entry *fs_entry;
    AIO_Ret_t status;

    if (fs == NULL || curr_offset == NULL)
        return AIO_BAD_INPUT_PTR;
    
    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);

    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;
    
    status = fs->driver->ops.tell(fs, curr_offset);

    return status;
    

}
AIO_Ret_t aio_seek(struct aio_fs *fs, size_t offset, enum aio_whence_t whence)
{
    struct aio_fs_entry *fs_entry;
    AIO_Ret_t status;

    if (fs == NULL)
        return AIO_BAD_INPUT_PTR;
    
    if (whence >= AIO_INVALID_WHENCE)
        return AIO_BAD_INPUT_PTR;

    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);

    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;
    
    status = fs->driver->ops.seek(fs, offset, whence);

    return status;
    
}
AIO_Ret_t aio_stat(struct aio_fs *fs, struct aio_stat *stat)
{
    struct aio_fs_entry *fs_entry;
    AIO_Ret_t status;

    if (fs == NULL || stat == NULL)
        return AIO_BAD_INPUT_PTR;
    
    /* Get the container of "fs" */
    fs_entry = aio_container_of(fs, struct aio_fs_entry, entry);

    if (validate_fs_entry(fs_entry) != AIO_SUCCESS)
        return AIO_FS_NOT_FOUND;

    status = fs->driver->ops.stat(fs, stat);

    return status;
}
static struct aio_fs_entry *alloc_new_fs_entry(void)
{
    struct aio_fs_entry *tmp;

    tmp = (struct aio_fs_entry*)malloc(sizeof(struct aio_fs_entry));

    if (tmp == NULL)
        return NULL;
    
    tmp->total_bytes_r = 0;
    tmp->total_bytes_w = 0;
    tmp->entry.driver = NULL;
    tmp->entry.priv = NULL;
    aio_list_init(&tmp->node);

    return tmp;
}

static void destroy_fs_entry(struct aio_fs_entry **entry)
{
    if (entry != NULL)
    {
        if (*entry != NULL)
        {
            if ((*entry)->entry.driver != NULL)
            {
                if ((*entry)->entry.driver->ops.close != NULL)
                    (*entry)->entry.driver->ops.close(&(*entry)->entry);
                (*entry)->entry.driver = NULL;
                (*entry)->entry.priv = NULL;
            }
            free(*entry);
            (*entry) = NULL;
        }
    }
}

static AIO_Ret_t validate_fs_entry(struct aio_fs_entry *fs_entry)
{
    struct aio_fs_entry *iter_fs_entry;
    struct aio_driver_entry *iter_driver;

    /*  Since we can't trust the user with it's provided fs pointer, we can't dereference
        fs_entry at this point. The alternative here is to loop over the registered drivers 
        and compare this pointer with their entries respectively
    */

    aio_list_for_each_entry(iter_driver, &drivers_list.node, node)
    {
        aio_list_for_each_entry(iter_fs_entry, &iter_driver->entries.node, node)
        {
            if (fs_entry == iter_fs_entry)
                return AIO_SUCCESS;
        }
    }

    return AIO_FS_NOT_FOUND;
}