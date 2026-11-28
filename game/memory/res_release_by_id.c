/*
 * res_release_by_id — releases every resource slot with a given id.
 *
 * Scans the 64 resource slots and calls res_slot_release for each slot that has a data word and
 * whose resource type equals the argument.
 *
 * ROM: 0x800A4AC4 (124 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

void res_slot_release(s32 i);
void pp_res_release_by_id(s32 a);

void pp_res_release_by_id(s32 a)
{
    s32 i;

    for (i = 0; i != 64; i++) {
        const ResSlot *slot = &ARRAY_AT(res_slots, i);
        if (slot->data != NULL && slot->type == a)
            res_slot_release(i);
    }
}
