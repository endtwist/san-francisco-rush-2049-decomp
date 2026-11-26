/*
 * movcoll_native.h -- the moving-collision tables as game/physics sees them.
 *
 * The table behind the global `movcoll_bodies` is `movcoll_body_slots` MovcollBody records, allocated from the game heap by venue_placements_spawn.
 * The model has no array-behind-a-pointer: the first record is the object the pointer types, the others are heap objects reached through their
 * addresses (nat_obj_at, the way the item table of movcoll_restore_tag is read). A negative index or a missing table is a fault. The index is not
 * tested against movcoll_body_slots.
 */
#ifndef MOVCOLL_NATIVE_H
#define MOVCOLL_NATIVE_H
#include "native/types.h"
#include "native/nat.h"

/* Item `index` of the moving-collision item table behind movcoll_items (movcoll_item_count of them): heap records the model has no array for. Every
 * function that walks the table (movcoll_disable_tag, movcoll_rotate, movcoll_translate) takes its items from here. */
static inline MovcollItem *movcoll_item(s32 index)
{
    return (MovcollItem *)nat_obj_at(NAT_SID_MovcollItem, nat_map_n64(movcoll_items) + (u32)index * 32u);
}

/* The body of index `index`. The index is Target.index, (s8)movcoll_body_count at the body's activation (physics/venue_object_node_activate.c), so
 * it is negative only from the 129th body of a venue on. The venues have at most 23: bodies are the objects of the kind-4 descriptors
 * (BLOCKNV, BOULDER, ELEVATOR1, GONDOLA1/2, MINITRAINN, MINITRAIN, PISTON, PLANE, TEETH, TRAINORG, TROLLEYNT, TROLLEY), all of category 4,
 * which only the spawn keys of the placement scenes make (no model node of a placement file matches a category-4 descriptor); the spawn keys
 * of the scenes whose names match a kind-4 descriptor are 13, 7, 9, 14, 16, 23 for TRACK1-6, 23 for OBSTACLE1 and 0 for the arenas and stunt
 * venues, which have no scene table (tools/native/venue_counts.py over the venue resources 101-138). */
static inline MovcollBody *movcoll_body(s32 index)
{
    if (index < 0 || movcoll_bodies == NULL)
        pp_fault("movcoll body index out of range", (u32)index);
    return (MovcollBody *)nat_obj_at(NAT_SID_MovcollBody, nat_map_n64(movcoll_bodies) + (u32)index * 64u);
}

#endif
