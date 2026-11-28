/*
 * movcoll_native.h -- the moving-collision tables as game/physics sees them.
 *
 * The table behind the global `movcoll_bodies` is `movcoll_body_slots` MovcollBody records, allocated from the game heap by venue_placements_spawn.
 * The records of both tables are reached by index (nat_table.h), as movcoll_restore_tag reads the item table. A missing table is a fault. The
 * index is not tested against movcoll_body_slots; a negative one names the heap bytes before the table, as the original's address does.
 */
#ifndef MOVCOLL_NATIVE_H
#define MOVCOLL_NATIVE_H
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_table.h"

/* Item `index` of the moving-collision item table behind movcoll_items (movcoll_item_count of them): heap records the model has no array for. Every
 * function that walks the table (movcoll_disable_tag, movcoll_rotate, movcoll_translate) takes its items from here. */
static inline MovcollItem *movcoll_item(s32 index)
{
    return NAT_TABLE_RECORD(MovcollItem, movcoll_items, index, 32u);
}

/* The body of index `index`. The index is Target.index, (s8)movcoll_body_count at the body's activation (physics/venue_object_node_activate.c), so
 * it is negative only from the 129th body of a venue on (the record that many bodies before the table, as the original's address names it). The venues have at most 23: bodies are the objects of the kind-4 descriptors
 * (BLOCKNV, BOULDER, ELEVATOR1, GONDOLA1/2, MINITRAINN, MINITRAIN, PISTON, PLANE, TEETH, TRAINORG, TROLLEYNT, TROLLEY), all of category 4,
 * which only the spawn keys of the placement scenes make (no model node of a placement file matches a category-4 descriptor); the spawn keys
 * of the scenes whose names match a kind-4 descriptor are 13, 7, 9, 14, 16, 23 for TRACK1-6, 23 for OBSTACLE1 and 0 for the arenas and stunt
 * venues, which have no scene table (tools/native/venue_counts.py over the venue resources 101-138). */
static inline MovcollBody *movcoll_body(s32 index)
{
    if (movcoll_bodies == NULL)
        pp_fault("movcoll body table missing", (u32)index);
    return NAT_TABLE_RECORD(MovcollBody, movcoll_bodies, index, 64u);
}

#endif
