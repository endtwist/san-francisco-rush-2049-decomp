/*
 * res_slot_loaded_get — returns a slot's type flag once it is loaded.
 *
 * Returns 0 if the slot (20 bytes each from 0x80156D38) has no data word (+12)
 * or its loaded byte (+1) is 0; otherwise returns the slot's byte +3.
 *
 * ROM: 0x80092D80 (76 bytes)
 */
#include "pp_rt.h"

s8 pp_res_slot_loaded_get(s32 arg0);

/* res_slot_loaded_get @ 0x80092D80 */
s8 pp_res_slot_loaded_get(s32 arg0)
{
    {
        u32 temp_v1;
        temp_v1 = (u32)(arg0 * 20) * 1u + 0x80156D38u;
        if (pp_ld_s32(temp_v1 + 12 * 1u) == 0)
            {
                return 0;
            }
        if (pp_ld_s8(temp_v1 + 1 * 1u) == 0)
            {
                return 0;
            }
        return pp_ld_s8(temp_v1 + 3 * 1u);
    }
}

PPRet pp_thunk_res_slot_loaded_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_res_slot_loaded_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_loaded_get = { "res_slot_loaded_get", 0x80092D80u, "i", 'i', 8, pp_thunk_res_slot_loaded_get, 'g' };
