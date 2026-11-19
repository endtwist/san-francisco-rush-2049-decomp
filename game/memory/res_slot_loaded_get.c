/*
 * res_slot_loaded_get — returns a slot's type flag once it is loaded.
 *
 * Returns 0 if the slot (20 bytes each from 0x80156D38) has no data word (+12)
 * or its loaded byte (+1) is 0; otherwise returns the slot's byte +3.
 *
 * ROM: 0x80092D80 (76 bytes)
 * Native: the slot index is checked against the table's 64 entries (NAT_AT); loaded_1 is the slot's loaded byte, loaded_3 its type flag.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

s8 pp_res_slot_loaded_get(s32 arg0);

/* The type flag (+3) of slot `arg0` when it has data and is marked loaded (+1); 0 otherwise. */
s8 pp_res_slot_loaded_get(s32 arg0)
{
    const arr_80156D38_t *slot = &NAT_AT(arr_80156D38, arg0);
    if (slot->p0C == 0)
        return 0;
    if (slot->loaded_1 == 0)
        return 0;
    return slot->loaded_3;
}

PPRet pp_thunk_res_slot_loaded_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_res_slot_loaded_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_loaded_get = { "res_slot_loaded_get", 0x80092D80u, "i", 'i', 8, pp_thunk_res_slot_loaded_get, 'g' };
