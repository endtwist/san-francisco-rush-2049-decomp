/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B7FF8
 *   ROM addr : 0x800B7FF8   size: 208 bytes   image: game (0x80086A50)
 *   subsystem: effects
 *   source   : SFRush2049-decomp/src/blob/func_800B7FF8.c (byte-matched; lock src/blob/func_800B7FF8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B7FF8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B7FF8(void);

/* func_800B7FF8 @ 0x800B7FF8: mechanically ported by port.py */
void pp_func_800B7FF8(void)
{
    {
        if (((pp_ld_s32(0x801174B4u) != (-1)) && ((((pp_ld_s32(0x801174B4u) & 2097152)) || ((pp_ld_s32(0x801174B4u) & 4194304))))))
            {
                if ((!pp_ld_s32(0x801170FCu)))
                    ({ u32 _t1 = 0x80116178u; pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)((pp_ld_f32(0x80123DE0u) * pp_ld_f32(0x8002EB94u))))); });
                if ((((((pp_ld_s32(0x8014A110u) == 0) || (pp_ld_s32(0x8014A110u) == 1)) || (pp_ld_s32(0x8014A110u) == 2)) || (pp_ld_s32(0x8014A110u) == 3)) || (pp_ld_s32(0x8014A110u) == 4)))
                    pp_call_v(0x800B7A40u, "i", "particles_update", 1, pp_ai((u32)(0)));
                if (((pp_ld_s32(0x8014A110u) == 6) || (pp_ld_s32(0x8014A110u) == 4)))
                    pp_call_v(0x80391B00u, "", "func_80391B00", 0);
            }
    }
}

PPRet pp_thunk_func_800B7FF8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B7FF8();
    return r;
}
const PPPortInfo pp_info_func_800B7FF8 = { "func_800B7FF8", 0x800B7FF8u, "", 'v', 32, pp_thunk_func_800B7FF8, 'g' };
