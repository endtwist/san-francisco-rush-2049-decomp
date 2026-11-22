/*
 * res_release_by_id — releases every resource slot with a given id byte.
 *
 * Scans the 64 resource slots (20 bytes each from 0x80156D38) and calls
 * res_slot_release for each slot that has a data word (+12) and whose byte +6
 * equals the argument.
 *
 * ROM: 0x800A4AC4 (124 bytes)
 * Native: the slots are arr_80156D38[64] (ResSlot: p0C the data word, type the owner byte); the release is still a registry call.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

void res_slot_release(s32 i);
void pp_res_release_by_id(s32 a);

/* res_release_by_id @ 0x800A4AC4: releases every slot that holds data and whose owner byte is `a`. */
void pp_res_release_by_id(s32 a)
{
    s32 i;

    for (i = 0; i != 64; i++) {
        const ResSlot *slot = &NAT_AT(arr_80156D38, i);
        if (slot->p0C != 0 && slot->type == a)
            res_slot_release(i);
    }
}

PPRet pp_thunk_res_release_by_id(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_release_by_id((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_release_by_id = { "res_release_by_id", 0x800A4AC4u, "i", 'v', 32, pp_thunk_res_release_by_id, 'g' };
