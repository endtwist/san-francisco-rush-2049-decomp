/*
 * list_insert_before — inserts an object into a list before a given entry.
 *
 * The list header has an `indirect` flag, a `doubly` flag, a count, a head and a tail. Each
 * object's link record holds next and, for doubly-linked lists, prev; in an indirect list the
 * object's first word points at its link record instead. A null object is ignored. With a
 * non-null `before` the object goes in front of it (a singly-linked list is scanned from the head
 * to find the predecessor); with before = NULL it is appended at the tail. The count is
 * incremented. Objects stay `void *` because the lists of the game hold records of many types.
 *
 * ROM: 0x80091FBC (352 bytes)
 */
#include "native/types.h"

typedef struct ListLink { void *next; void *prev; } ListLink;
typedef struct ListHead { u8 indirect; u8 doubly; u32 count; void *head; void *tail; } ListHead;
typedef struct ListObj { ListLink *link; } ListObj;

void pp_list_insert_before(ListHead *list, void *object, void *before);

/* The link record of an object: the object itself, or in an indirect list the record its first member points to. */
static ListLink *list_link(const ListHead *list, void *object)
{
    return list->indirect ? ((ListObj *)object)->link : (ListLink *)object;
}

/* Inserts `object` before `before` (NULL: at the tail) and counts it. The object's own link is rewritten last (next = before), so the
 * predecessor scan of a singly-linked list sees the object's previous link when it continues after the splice, as the original does. */
void pp_list_insert_before(ListHead *list, void *object, void *before)
{
    ListLink *node;
    ListLink *at;
    void *current;
    ListLink *header;
    void *next;
    if (object == NULL)
        return;
    node = list_link(list, object);
    at = before != NULL ? list_link(list, before) : NULL;
    if (before != NULL) {
        if (list->doubly) {
            if (at->prev != NULL)
                list_link(list, at->prev)->next = object;
            else
                list->head = object;
            node->prev = at->prev;
            at->prev = object;
        } else if (before == list->head) {
            list->head = object;
        } else {
            current = list->head;
            while (current != NULL) {
                header = list_link(list, current);
                next = header->next;
                if (before == next) {
                    header->next = object;
                    next = list_link(list, current)->next;
                }
                current = next;
            }
        }
    } else {
        if (list->doubly)
            node->prev = list->tail;
        if (list->tail != NULL)
            list_link(list, list->tail)->next = object;
        else
            list->head = object;
        list->tail = object;
    }
    node->next = before;
    list->count = list->count + 1;
}
