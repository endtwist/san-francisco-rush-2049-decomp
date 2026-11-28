/*
 * event.h -- the two lists of sound event nodes (the free list and the active list, EventList records) on typed node pointers.
 *
 * Both lists are the game's generic list (list_insert_before / list_remove, game/memory) with direct links: a header of two flag bytes
 * (indirect, doubly), the count and the head and tail node pointers. The nodes are EventNode records whose first two members are the
 * next and previous node pointers, so a list is passed to the routines as (HostList *)&event_list. An indirect list does not occur
 * (voice_manager_start clears the flag of both).
 */
#ifndef NATIVE_EVENT_H
#define NATIVE_EVENT_H
#include "native/types.h"
#include "native/layout.h"
#include "native/list.h"


HOST_LIST_CHECK(EventList, head, tail);
#endif
