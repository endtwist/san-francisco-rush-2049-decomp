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

PPRet pp_thunk_list_insert_before(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 la = a[0].v.i, w0 = nb_get_u32(la);
    ListHead list;
    u32 head, tail, count0;
    void *object, *before;
    list.indirect = (u8)(w0 >> 24); list.doubly = (u8)(w0 >> 16);
    count0 = list.count = nb_get_u32(la + 4);
    head = nb_get_u32(la + 8); tail = nb_get_u32(la + 12);
    list.head = lk_load(head, list.indirect != 0, list.indirect != 0);
    list.tail = lk_load(tail, list.indirect != 0, list.indirect != 0);
    object = lk_load(a[1].v.i, list.indirect != 0, list.indirect != 0);
    before = lk_load(a[2].v.i, list.indirect != 0, list.indirect != 0);
    pp_list_insert_before(&list, object, before);
    lk_store();
    if (lk_n64(list.head) != head) nb_put_u32(la + 8, lk_n64(list.head));
    if (lk_n64(list.tail) != tail) nb_put_u32(la + 12, lk_n64(list.tail));
    if (list.count != count0) nb_put_u32(la + 4, list.count);
    lk_free();
    return r;
}
const PPPortInfo pp_info_list_insert_before = { "list_insert_before", 0x80091FBCu, "iii", 'v', 32, pp_thunk_list_insert_before, 'g' };
