#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "aio_driver.h"

struct file_drvr_priv
{
    FILE *fd;
    size_t file_size;
};

/* Internal helpers */
static struct file_drvr_priv *alloc_priv(void);
static void destroy_priv(struct file_drvr_priv **priv_ptr);
static AIO_Ret_t file_get_size(FILE *fd, size_t *file_size);

/* Public OPS */
static AIO_Ret_t file_init(void);
static AIO_Ret_t file_open(struct aio_fs *fs, const char *path);
static AIO_Ret_t file_close(struct aio_fs *fs);
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf);
static AIO_Ret_t file_tell(struct aio_fs *fs, size_t *curr_offset);
static AIO_Ret_t file_seek(struct aio_fs *fs, size_t offset, enum aio_whence_t whence);
static AIO_Ret_t file_stat(struct aio_fs *fs, struct aio_stat *stat);
static AIO_Ret_t file_exit(void);

static struct aio_driver file_drvr = 
{
    .driver_name = "File driver",
    .scheme = "FILE",
    .type = E_AIO_DRIVER_PHYSICAL_TYPE,
    .init = file_init,
    .open = file_open,
    .exit = file_exit,
    .ops = {
        .close = file_close,
        .read = file_read,
        .tell = file_tell,
        .seek = file_seek,
        .stat = file_stat,
    }
};

static AIO_Ret_t file_open(struct aio_fs *fs, const char *path)
{
    AIO_Ret_t status;
    struct file_drvr_priv *priv;

    if (fs == NULL || path == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto return_status;
    }

    fs->priv = alloc_priv();
    if (fs->priv == NULL)
    {
        status = AIO_ALLOC_FAIL;
        goto return_status;
    }

    priv = fs->priv;

    priv->fd = fopen(path, "rb");
    if (priv->fd == NULL)
    {
        if (errno == ENOENT)
        {
            status = AIO_OPEN_PATH_FAIL;
            goto cleanup_failure;
        }
    }
    
    status = file_get_size(priv->fd, &priv->file_size);

    if (status != AIO_SUCCESS)
        goto cleanup_failure;

    status = AIO_SUCCESS;
    goto return_status;


cleanup_failure:
    destroy_priv((struct file_drvr_priv**)&(fs->priv));

return_status:
    return status;

}
static AIO_Ret_t file_init(void)
{
    printf("FILE DRIVER : Call to init !\n");
    return AIO_SUCCESS;

}

static AIO_Ret_t file_close(struct aio_fs *fs)
{
    if (fs == NULL)
        return AIO_BAD_INPUT_PTR;
    
    destroy_priv((struct file_drvr_priv**)&(fs->priv));

    return AIO_SUCCESS;

}
static AIO_Ret_t file_read(struct aio_fs *fs, size_t len, size_t *bytes_read, void *buf)
{
    AIO_Ret_t status;
    struct file_drvr_priv *priv;
    size_t r_count;

    if(fs == NULL || len == 0 || bytes_read == NULL || buf == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    priv = (struct file_drvr_priv*)fs->priv;

    r_count = fread(buf, 1, len, priv->fd);

    if (ferror(priv->fd))
    {
        *bytes_read = 0;
        status = AIO_READ_FAILURE;

    }
    else
    {
        *bytes_read = r_count;

        if (feof(priv->fd))
            status = AIO_READ_EOF;
        else
            status = AIO_SUCCESS;
    }

    return status;

}
static AIO_Ret_t file_tell(struct aio_fs *fs, size_t *curr_offset)
{
    struct file_drvr_priv *priv;
    size_t offset;

    if (fs == NULL || curr_offset == NULL)
        return AIO_BAD_INPUT_PTR;

    priv = (struct file_drvr_priv*)fs->priv;

    offset = ftell(priv->fd);

    if (ftell(priv->fd) == -1)
    {
        *curr_offset = 0;
        return AIO_TELL_ERROR;
    }
    else
    {
        *curr_offset = offset;
        return AIO_SUCCESS;
    }
}

static AIO_Ret_t file_seek(struct aio_fs *fs, size_t offset, enum aio_whence_t whence)
{
    struct file_drvr_priv *priv;
    int seek_sts;

    if (fs == NULL)
        return AIO_BAD_INPUT_PTR;

    priv = (struct file_drvr_priv*)fs->priv;
    
    seek_sts = fseek(priv->fd, offset, (int)whence);

    if (seek_sts != 0)
        return AIO_SEEK_ERROR;
    else
        return AIO_SUCCESS;

}

static AIO_Ret_t file_stat(struct aio_fs *fs, struct aio_stat *stat)
{
    AIO_Ret_t status;
    struct file_drvr_priv *priv;
    
    if (fs == NULL || stat == NULL)
        return AIO_BAD_INPUT_PTR;
    
    priv = (struct file_drvr_priv*)fs->priv;

    status = file_get_size(priv->fd, &priv->file_size);

    if (status != AIO_SUCCESS)
        return status;
    

    stat->file_size = priv->file_size;

    return AIO_SUCCESS;
}

static AIO_Ret_t file_exit(void)
{
    printf("FILE DRIVER : Call to EXIT \n");

    return AIO_SUCCESS;

}

static struct file_drvr_priv *alloc_priv(void)
{
    struct file_drvr_priv *tmp;

    tmp = (struct file_drvr_priv*)malloc(sizeof(struct file_drvr_priv));
    if (tmp == NULL)
        return NULL;
    
    tmp->fd = NULL;
    tmp->file_size = 0;

    return tmp;
}

static void destroy_priv(struct file_drvr_priv **priv_ptr)
{
    if (priv_ptr != NULL)
    {
        if (*priv_ptr != NULL)
        {

            if ((*priv_ptr)->fd != NULL)
            {
                fclose((*priv_ptr)->fd);
                (*priv_ptr)->fd = NULL;
            }

            free(*priv_ptr);
            *priv_ptr = NULL;
        }
    }
}

static AIO_Ret_t file_get_size(FILE *fd, size_t *file_size)
{
    AIO_Ret_t status;

    /* Go to the end of the file pointer */
    if (fseek(fd, 0, SEEK_END) == -1)
    {
        status = AIO_SEEK_ERROR;
        goto error_handler;
    }

    /* Get the size file */
    if ((*file_size = ftell(fd)) == 0)
    {
        status = AIO_TELL_ERROR;
        goto error_handler;
    }

    /* Rewind back to the beginning of the file pointer */
    if (fseek(fd, 0, SEEK_SET) == -1)
    {
        status = AIO_SEEK_ERROR;
        goto error_handler;
    }

    status = AIO_SUCCESS;
    goto return_status;

error_handler:
    *file_size = 0;

return_status:
    return status;

}
AIO_REGISTER_DRIVER(file_drvr);
