/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C4C9C
 *   ROM addr : 0x800C4C9C   size: 92 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C4C9C.c (byte-matched; lock src/blob/func_800C4C9C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C4C9C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C4C9C(u32 arg0, s16 arg1);

/* func_800C4C9C @ 0x800C4C9C: mechanically ported by port.py */
void pp_func_800C4C9C(u32 arg0, s16 arg1)
{
    {
        u32 temp_v0;
        (temp_v0 = (u32)((((0x80152818u + (u32)(pp_ld_s16(((u32)((((u32)(((u32)(arg0))) + (u32)((1990)) * 1u)))))) * 952u) + 236 /*.pad0EC*/) + (u32)(552) * 1u)));
        pp_st_s16(((u32)((((u32)(((u32)(temp_v0))) + (u32)((36)) * 1u)))), arg1);
        pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((32)) * 1u)))), ((f32)(pp_ld_f32(0x801543CCu))));
        pp_st_s16(((u32)((((u32)(((u32)(temp_v0))) + (u32)((38)) * 1u)))), ((s16)((-1))));
        pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((0)) * 1u)))), 0x1.4000000000000p+4f);
        pp_st_f32(((u32)((((u32)(((u32)(temp_v0))) + (u32)((4)) * 1u)))), 0x0.0p+0f);
    }
}

PPRet pp_thunk_func_800C4C9C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C4C9C((u32)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C4C9C = { "func_800C4C9C", 0x800C4C9Cu, "ii", 'v', 32, pp_thunk_func_800C4C9C, 'g' };
