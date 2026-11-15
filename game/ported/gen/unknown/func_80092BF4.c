/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092BF4
 *   ROM addr : 0x80092BF4   size: 100 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092BF4.c (byte-matched; lock src/blob/func_80092BF4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092BF4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80092BF4(s16 idx, u32 v1, u32 v2);

/* func_80092BF4 @ 0x80092BF4: mechanically ported by port.py */
void pp_func_80092BF4(s16 idx, u32 v1, u32 v2)
{
    {
        u32 r = (u32)((0x80139320u + (u32)(idx) * 64u));
        s16 a;
        s16 b;
        u32 m;
        (a = (s16)(((s16)(pp_ld_s32((r + 20 /*PlayerRec.w14*/))))));
        pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(v1));
        (b = (s16)(((s16)(pp_ld_s32((r + 20 /*PlayerRec.w14*/))))));
        (m = (u32)((0x8012E700u + (u32)(b) * 68u)));
        pp_st_u32((m + 64 /*ModelSlot.v40*/), pp_ld_u32(v2));
    }
}

PPRet pp_thunk_func_80092BF4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80092BF4((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092BF4 = { "func_80092BF4", 0x80092BF4u, "iii", 'v', 32, pp_thunk_func_80092BF4, 'g' };
