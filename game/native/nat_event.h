/*
 * nat_event.h -- the two lists of sound event nodes (the free list and the active list, EventList records) on typed node pointers.
 *
 * Both lists are the game's generic list (list_insert_before / list_remove, game/memory) with direct links: a header of two flag bytes
 * (indirect, doubly), the count and the head and tail node pointers. The nodes are heap_800992AC_384 records whose first two members are the
 * next and previous node pointers, so a list is passed to the routines as (NatList *)&event_list. An indirect list does not occur
 * (bg_gfx_init clears the flag of both).
 */
#ifndef NAT_EVENT_H
#define NAT_EVENT_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_list.h"

typedef heap_800992AC_384 EventNode;

NAT_LIST_CHECK(EventList, head, tail);
#endif
