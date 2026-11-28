/*
 * res_slot_find — finds the resource slot holding a given id.
 *
 * Scans the 64 slots and returns the index of the first one with a data word, a resource type equal
 * to id and, when sub_type is not negative, a sub-type equal to sub_type. Returns -1 if none.
 *
 * ROM: 0x80097694 (260 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"

s32 pp_res_slot_find(s32 id, s8 sub_type);

s32 pp_res_slot_find(s32 id, s8 sub_type)
{
    s32 i;
    for (i = 0; i < 64; i++) {
        const ResSlot *slot = &ARRAY_AT(res_slots, i);
        if (slot->data != NULL && id == slot->type && (sub_type < 0 || sub_type == slot->sub))
            return i;
    }
    return -1;
}
