/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CDA60
 *   ROM addr : 0x800CDA60   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: objects
 *   source   : SFRush2049-decomp/src/blob/func_800CDA60.c (byte-matched; lock src/blob/func_800CDA60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CDA60.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800CDA60(u32 a0, u8 a1, u8 a2);

/* func_800CDA60 @ 0x800CDA60: mechanically ported by port.py */
s8 pp_func_800CDA60(u32 a0, u8 a1, u8 a2)
{
    {
        return pp_ld_s8(((pp_ld_u32(pp_ld_u32((pp_ld_u32((a0 + 0 /*.mid*/)) + 44 /*.inner*/))) + 1860 /*.tab*/) + (u32)(((((s32)(a1)) * 16) + ((s32)(a2)))) * 1u));
    }
}

PPRet pp_thunk_func_800CDA60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800CDA60((u32)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CDA60 = { "func_800CDA60", 0x800CDA60u, "iii", 'i', 8, pp_thunk_func_800CDA60, 'g' };
