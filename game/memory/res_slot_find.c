/*
 * res_slot_find — finds the resource slot holding a given id.
 *
 * Scans the 64 slots and returns the index of the first one with a data word, a resource type equal
 * to arg0 and, when arg1 is not negative, a sub-type equal to arg1. Returns -1 if none.
 *
 * ROM: 0x80097694 (260 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

s32 pp_res_slot_find(s32 arg0, s8 arg1);

s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    s32 i;
    for (i = 0; i < 64; i++) {
        const ResSlot *slot = &NAT_AT(res_slots, i);
        if (slot->p0C != 0 && arg0 == slot->type && (arg1 < 0 || arg1 == slot->sub))
            return i;
    }
    return -1;
}
