/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800ABB58
 *   ROM addr : 0x800ABB58   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800ABB58.c (byte-matched; lock src/blob/func_800ABB58.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800ABB58.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800ABB58(s32 arg0);

/* func_800ABB58 @ 0x800ABB58: mechanically ported by port.py */
f32 pp_func_800ABB58(s32 arg0)
{
    {
        s32 idx;
        s32 sub;
        u32 e;
        (idx = (s32)((arg0 >> 10)));
        if ((idx >= ((s32)(pp_ld_u8(((u32)(0x80140BDCu)))))))
            {
                return 0x0.0p+0f;
            }
        (e = (u32)(((u32)((((u32)(((u32)(0x801161F4u))) + (u32)((idx * 8)) * 1u))))));
        (sub = (s32)((arg0 & 1023)));
        if ((sub >= pp_ld_s32((e + 4 /*.count*/))))
            {
                return 0x0.0p+0f;
            }
        return pp_ld_f32(((u32)((((u32)(((u32)(pp_ld_u32((e + 0 /*.ptr*/))) + (u32)((sub * 88)) * 1u)) + (u32)(16) * 1u)))));
    }
}

PPRet pp_thunk_func_800ABB58(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800ABB58((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800ABB58 = { "func_800ABB58", 0x800ABB58u, "i", 'f', 32, pp_thunk_func_800ABB58, 'g' };
