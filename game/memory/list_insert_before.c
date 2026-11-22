/*
 * list_insert_before — inserts an object into a list before a given entry.
 *
 * The list header has an indirect byte (+0), a doubly-linked byte (+1), a count
 * (+4), a head (+8) and a tail (+12). Each object's link record holds next
 * (+0) and, for doubly-linked lists, prev (+4); in an indirect list the
 * object's first word points at its link record instead. A null object is
 * ignored. With a non-null "before" the object goes in front of it (a
 * singly-linked list is scanned from the head to find the predecessor);
 * with before = 0 it is appended at the tail. The count is incremented.
 *
 * ROM: 0x80091FBC (352 bytes)
 * Native: the header is a ListHead with pointer head and tail, the link record a ListLink (next, prev as object pointers), an object of an indirect list a record whose first member points to its link record. Objects stay `void *` because the lists of the game hold records of many types; the model keeps their link words as u32 members, so the thunk presents them as typed shadows (nat_links.h). Nothing is read through an address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_links.h"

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
