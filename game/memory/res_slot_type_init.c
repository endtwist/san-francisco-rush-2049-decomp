/*
 * res_slot_type_init — sets a slot's type flag from its resource id.
 *
 * Stores the byte at 0x801234AC + id (the slot's byte +6) into the slot's byte
 * +3. If that value is non-zero and the slot index is not below the byte at
 * 0x80140BDC, the byte is raised to index + 1.
 *
 * ROM: 0x800972C4 (88 bytes)
 */
#include "pp_rt.h"

void pp_res_slot_type_init(s32 arg0);

/* res_slot_type_init @ 0x800972C4 */
void pp_res_slot_type_init(s32 arg0)
{
    {
        if (pp_st_s8(0x80156D38u + (u32)arg0 * 20u + 3 /*ResSlot.f3*/, pp_ld_s8(0x801234ACu + pp_ld_u8(0x80156D38u + (u32)arg0 * 20u + 6 /*ResSlot.type*/) * 1u)) != 0)
            {
                if (!(arg0 < pp_ld_u8(0x80140BDCu)))
                    {
                        pp_st_u8(0x80140BDCu, (u8)(arg0 + 1));
                    }
            }
    }
}

PPRet pp_thunk_res_slot_type_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_res_slot_type_init((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_res_slot_type_init = { "res_slot_type_init", 0x800972C4u, "i", 'v', 32, pp_thunk_res_slot_type_init, 'g' };
