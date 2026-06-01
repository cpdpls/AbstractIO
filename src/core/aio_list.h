#ifndef __AIO_LIST_H__
#define __AIO_LIST_H__

#include <stdlib.h>

#define aio_offsetof(TYPE, MEMBER) ((size_t) &((TYPE *)0)->MEMBER)

#define aio_container_of(ptr, type, member) ({				\
  void *__mptr = (void *)(ptr);					\
  ((type *)(__mptr - aio_offsetof(type, member))); })

#define aio_list_entry(ptr, type, member) \
	aio_container_of(ptr, type, member)

#define aio_list_first_entry(ptr, type, member) \
	aio_list_entry((ptr)->next, type, member)
    
#define aio_list_entry_is_head(pos, head, member)				\
	aio_list_is_head(&pos->member, (head))

#define aio_list_next_entry(pos, member) \
	aio_list_entry((pos)->member.next, typeof(*(pos)), member)

#define aio_list_for_each_entry(pos, head, member)				\
    for (pos = aio_list_first_entry(head, typeof(*pos), member);	\
        !aio_list_entry_is_head(pos, head, member);			\
        pos = aio_list_next_entry(pos, member))

#define aio_list_for_each_entry_safe(pos, n, head, member)			\
	for (pos = aio_list_first_entry(head, typeof(*pos), member),	\
		n = aio_list_next_entry(pos, member);			\
	     !aio_list_entry_is_head(pos, head, member); 			\
	     pos = n, n = aio_list_next_entry(n, member))
        
struct aio_list {
    struct aio_list *prev;
    struct aio_list *next;
};


static inline int aio_list_is_head(const struct aio_list *list, const struct aio_list *head)
{
	return list == head;
}

static void aio_list_init(struct aio_list *head)
{
    if (head != NULL)
    {
        head->next = head;
        head->prev = head;
    }
}
static void aio_list_insert(struct aio_list *entry, struct aio_list *head)
{
    struct aio_list *first;

    if (entry != NULL || head != NULL)
    {
        head->next->prev = entry;
        entry->next  = head->next;
        entry->prev = head;
        head->next = entry;
    }
    
}
static void aio_list_delete(struct aio_list *entry)
{
    entry->next->prev = entry->prev;
    entry->prev->next = entry->next;
}

#endif