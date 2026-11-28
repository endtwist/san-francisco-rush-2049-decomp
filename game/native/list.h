/*
 * list.h -- the game's generic intrusive lists (list_insert_before / list_remove, game/memory) on the typed list headers of the model.
 *
 * A list header of the model that holds its head and tail as typed pointers (u8 indirect, u8 doubly, count at +4, head, tail) has the layout of
 * HostList, and an element record that begins with two pointers (next, prev) is the link record the routines expect: the elements of a
 * direct list are those records, those of an indirect list reach theirs through their first pointer member (ProfileRef.slot, PakEntrySlot.entry,
 * PakNoteHandle.note). The routines are the native functions of the units list_insert_before.c / list_remove.c.
 * HOST_LIST_CHECK(T, head, tail) is the compile time check of a header type; the header is then passed as (HostList *)&header.
 */
#ifndef NATIVE_LIST_H
#define NATIVE_LIST_H
#include <stddef.h>
#include "native/host.h"

void pp_list_insert_before(HostList *list, void *object, void *before);
void pp_list_remove(HostList *list, void *object);

/* file scope check that the header type `T` has the layout of HostList (count at +4 is the third member of every header type) */
#define HOST_LIST_CHECK(T, head_member, tail_member)                                                                   \
    _Static_assert(sizeof(T) == sizeof(HostList) && offsetof(T, head_member) == offsetof(HostList, head) &&             \
                   offsetof(T, tail_member) == offsetof(HostList, tail), #T " has the layout of a list header")
#endif
