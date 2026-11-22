/*
 * list_remove — removes an object from a list.
 *
 * Uses the same list layout as list_insert_before (indirect and doubly-linked
 * bytes, count, head, tail). A null object is ignored. A doubly-linked list is
 * unlinked through the neighbours' prev and next words; a singly-linked list
 * is scanned from the head to find the predecessor. Head and tail are fixed up
 * and the count is decremented (even if a singly-linked scan did not find the
 * object).
 *
 * ROM: 0x8009211C (348 bytes)
 * Native: the header is a ListHead (pointer head and tail), the link record a ListLink, an object of an indirect list a record whose
 * first member points to its link record; objects stay `void *` because the lists hold records of many types (the thunk presents the
 * link words as typed shadows, nat_links.h, as in list_insert_before).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_links.h"

typedef struct ListLink { void *next; void *prev; } ListLink;
typedef struct ListHead { u8 indirect; u8 doubly; u32 count; void *head; void *tail; } ListHead;
typedef struct ListObj { ListLink *link; } ListObj;

void pp_list_remove(ListHead *list, void *object);

/* The link record of an object: the object itself, or in an indirect list the record its first member points to. */
static ListLink *list_link(const ListHead *list, void *object)
{
    return list->indirect ? ((ListObj *)object)->link : (ListLink *)object;
}

/* list_remove @ 0x8009211C: unlinks `object` (NULL is ignored) and counts it out, also when a singly-linked scan does not find it. */
void pp_list_remove(ListHead *list, void *object)
{
    ListLink *node;
    void *current;
    ListLink *header;
    void *next;
    if (object == NULL)
        return;
    node = list_link(list, object);
    if (list->doubly) {
        if (node->next != NULL)
            list_link(list, node->next)->prev = node->prev;
        else
            list->tail = node->prev;
        if (node->prev != NULL)
            list_link(list, node->prev)->next = node->next;
        else
            list->head = node->next;
    } else if (object == list->head) {
        list->head = node->next;
        if (list->head == NULL)
            list->tail = NULL;
    } else {
        for (current = list->head; current != NULL; current = next) {
            header = list_link(list, current);
            next = header->next;
            if (object == next) {
                header->next = node->next;
                if (node->next == NULL)
                    list->tail = current;
                break;
            }
        }
    }
    list->count = list->count - 1;
}
