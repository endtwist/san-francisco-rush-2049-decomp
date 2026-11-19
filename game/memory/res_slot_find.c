/*
 * res_slot_find — finds the resource slot holding a given id.
 *
 * Scans the 64 slots (20 bytes each from 0x80156D38) and returns the index of
 * the first one with a data word (+12), id byte (+6) equal to arg0, and, when
 * arg1 is not negative, sub-id byte (+5) equal to arg1. Returns -1 if none.
 *
 * ROM: 0x80097694 (260 bytes)
 * Native: the slot table is arr_80156D38[64] (typed ResSlot records: p0C the data address word, type the resource id, sub); the bound of the scan is the table length.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

s32 pp_res_slot_find(s32 arg0, s8 arg1);

/* The index of the first slot with data whose resource id is `arg0` and, when `arg1` is not negative, whose sub-type is `arg1`; -1 when none. */
s32 pp_res_slot_find(s32 arg0, s8 arg1)
{
    s32 i;
    for (i = 0; i < 64; i++) {
        const arr_80156D38_t *slot = &NAT_AT(arr_80156D38, i);
        if (slot->p0C != 0 && arg0 == slot->type && (arg1 < 0 || arg1 == slot->sub))
            return i;
    }
    return -1;
}

PPRet pp_thunk_res_slot_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_res_slot_find((s32)a[0].v.i, (s8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_find = { "res_slot_find", 0x80097694u, "ii", 'i', 32, pp_thunk_res_slot_find, 'g' };
