/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E9234
 *   ROM addr : 0x800E9234   size: 148 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E9234.c (byte-matched; lock src/blob/func_800E9234.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/func_800E9234.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E9234(u32 arg0);

/* func_800E9234 @ 0x800E9234: mechanically ported by port.py */
void pp_func_800E9234(u32 arg0)
{
    {
        s8 temp_v0;
        pp_st_s8(arg0 + 862 * 1u, 2);
        temp_v0 = pp_ld_s8(arg0 + 860 * 1u);
        pp_st_s8(arg0 + 861 * 1u, pp_ld_s8(arg0 + 862 * 1u));
        if (pp_ld_s32(0x801174B4u) & 8)
            {
                pp_st_f32(0x801526E0u + (u32)temp_v0 * 4u, 5.0f);
                pp_st_f32(0x801526F8u + (u32)temp_v0 * 4u, 2.0e1f);
            }
        else
            {
                pp_st_f32(0x801526E0u + (u32)temp_v0 * 4u, 3.0f);
                pp_st_f32(0x801526F8u + (u32)temp_v0 * 4u, 16.0f);
            }
        pp_st_s8(0x80152574u + (u32)temp_v0 * 1u, 1);
    }
}

PPRet pp_thunk_func_800E9234(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E9234(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E9234 = { "func_800E9234", 0x800E9234u, "i", 'v', 32, pp_thunk_func_800E9234, 'g' };
