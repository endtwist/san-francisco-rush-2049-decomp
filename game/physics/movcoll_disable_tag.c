/*
 * movcoll_disable_tag -- switches off the moving-collision faces that carry a tag.
 *
 * Walks the moving-collision item table (MovcollItem records, movcoll_items, count movcoll_count) and, for each item whose id equals the argument, sets
 * the mode halfword of its output face record (CollPoly, coll_face) to 15.
 *
 * ROM: 0x800B2CB4
 */
#include "movcoll_native.h"
#include "contact_native.h"

void movcoll_disable_tag(u32 id);

void movcoll_disable_tag(u32 id)
{
    s32 i;

    for (i = 0; i < movcoll_item_count.count; i++) {
        const MovcollItem *item = movcoll_item(i);

        if (item->id == id)
            coll_face(item->poly)->type = 15;
    }
}
