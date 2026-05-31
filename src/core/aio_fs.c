#include <stdlib.h>
#include "aio_fs.h"
#include "aio_errno.h"

void aio_fs_unalloc(struct aio_fs **fs);

struct aio_fs *aio_fs_alloc_empty(void)
{
    struct aio_fs *tmp_fs;

    tmp_fs = (struct aio_fs*)malloc(sizeof(struct aio_fs));

    if (tmp_fs == NULL)
        return NULL;
    
    tmp_fs->logical_path = NULL;
    tmp_fs->file_size = 0;
    tmp_fs->next = NULL;
    tmp_fs->prev = NULL;
    tmp_fs->private = NULL;
    tmp_fs->prive_size = 0;

    return tmp_fs;
}

AIO_Ret_t aio_fs_remove(struct aio_fs **head, struct aio_fs *fs)
{
    AIO_Ret_t status;
    struct aio_fs *tmp_fs;

    if (head == NULL || fs == NULL)
    {
        status = AIO_BAD_INPUT_PTR;
        goto return_status;
    }

    tmp_fs = *head;

    if (tmp_fs == NULL)
    {
        status = AIO_FS_NOT_FOUND;
        goto return_status;
    }
    else
    {
        do
        {
            /* fs found ! We need to remove it now*/
            if (fs == tmp_fs)
            {
                tmp_fs->next->prev = tmp_fs->prev;
                tmp_fs->prev->next = tmp_fs->next;

                if (tmp_fs == *head)
                    *head = tmp_fs->next;
                
                aio_fs_unalloc(&tmp_fs);
                break;
            }
            tmp_fs = tmp_fs->next;
        }while (tmp_fs != *head);

    }

    status = AIO_SUCCESS;

return_status:
    return status;
}

AIO_Ret_t aio_fs_add(struct aio_fs *head, struct aio_fs *fs)
{
    struct aio_fs *first_node;

    if (head == NULL || fs == NULL)
    {
        return AIO_BAD_INPUT_PTR;
    }

    first_node = head->next;
    fs->next = first_node;
    fs->prev = head;

    first_node->prev = fs;
    head->next = fs;

    return AIO_SUCCESS;

}
void aio_fs_destroy(struct aio_fs **head)
{
    struct aio_fs *tmp_node;
    struct aio_fs *next_node;

    if (head != NULL)
    {
        if (*head != NULL)
        {
            tmp_node = *head;

            do
            {
                next_node = tmp_node->next;
                aio_fs_unalloc(&tmp_node);
                tmp_node = next_node;
            } while (tmp_node != *head);

            *head = NULL;
        }
    }

}

struct aio_fs *aio_fs_find_fs(struct aio_fs *head, struct aio_fs *fs)
{
    struct aio_fs *tmp_fs;

    if (head == NULL || fs == NULL)
    {
        return NULL;
    }

    tmp_fs = head;

    do
    {
        if (tmp_fs == fs)
            return tmp_fs;

        tmp_fs = tmp_fs->next;
    }while (tmp_fs != head);

}

void aio_fs_unalloc(struct aio_fs **fs)
{
    if (fs != NULL)
    {
        if (*fs != NULL)
        {
            if ((*fs)->logical_path != NULL)
            {
                free((*fs)->logical_path);
                (*fs)->logical_path = NULL;
            }
            if ((*fs)->private != NULL)
            {
                free((*fs)->private);
                (*fs)->private = NULL;

            }
            (*fs)->prive_size = 0;
            (*fs)->prev = NULL;
            (*fs)->next = NULL;
            (*fs)->file_size = 0;
        }
    }
}