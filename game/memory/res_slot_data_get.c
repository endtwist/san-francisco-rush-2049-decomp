/*
 * res_slot_data_get — returns a resource slot's data word.
 *
 * Calls res_debug_hook and returns the word at +12 of the slot (20 bytes each
 * from 0x80156D38). The file includes a private copy of res_debug_hook.
 *
 * ROM: 0x80096298 (60 bytes)
 * Native: the slot index is checked against the table's 64 entries; the returned data word is an address value of the resource block (p0C is a u32 in the model).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat.h"

u32 pp_res_slot_data_get(s32 index);

/* The data address of resource slot `index` (the table has 64 slots). */
u32 pp_res_slot_data_get(s32 index)
{
    return NAT_AT(arr_80156D38, index).p0C;
}

PPRet pp_thunk_res_slot_data_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_res_slot_data_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_data_get = { "res_slot_data_get", 0x80096298u, "i", 'i', 32, pp_thunk_res_slot_data_get, 'g' };
