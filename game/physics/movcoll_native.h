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

static inline MovcollBody *movcoll_body(s32 index)
{
    if (index < 0 || movcoll_bodies == NULL)
        pp_fault("movcoll body index out of range", (u32)index);
    return (MovcollBody *)nat_obj_at(NAT_SID_MovcollBody, nat_map_n64(movcoll_bodies) + (u32)index * 64u);
}

#endif
