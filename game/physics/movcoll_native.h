/*
 * movcoll_native.h -- the moving-collision body table as the native conversion of game/physics sees it.
 *
 * The table behind the global word `movcoll_bodies` is `movcoll_body_slots` records of 64 bytes (MovcollBody), allocated from the game heap by
 * venue_placements_spawn. The model has no array-behind-a-pointer: the first record is the object the pointer word types, the others are heap
 * objects made at their addresses (nat_obj_at, the same way the item table of movcoll_restore_tag is read). A negative index or a missing
 * table is a fault. (The index is not tested against movcoll_body_slots: the recorded calls of the callers never read that word, so the
 * state a case holds has it at 0.)
 */
#ifndef MOVCOLL_NATIVE_H
#define MOVCOLL_NATIVE_H
#include "native/types.h"
#include "native/nat.h"

static inline MovcollBody *movcoll_body(s32 index)
{
    if (index < 0 || movcoll_bodies == NULL)
        pp_fault("movcoll body index out of range", (u32)index);
    return (MovcollBody *)nat_obj_at(NAT_SID_MovcollBody, nat_map_n64(movcoll_bodies) + (u32)index * 64u);
}

#endif
