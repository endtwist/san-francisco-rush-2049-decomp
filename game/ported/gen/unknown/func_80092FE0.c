/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092FE0
 *   ROM addr : 0x80092FE0   size: 188 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092FE0.c (byte-matched; lock src/blob/func_80092FE0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092FE0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80092FE0(s16 idx, u32 val);

/* func_80092FE0 @ 0x80092FE0: mechanically ported by port.py */
void pp_func_80092FE0(s16 idx, u32 val)
{
    {
        u32 r = (u32)((0x80139320u + (u32)(idx) * 64u));
        s16 a;
        s16 b;
        s16 c;
        s16 d;
        s16 e;
        s16 f;
        (a = (s16)(pp_ld_s16((r + 2 /*PlayerRec.a*/))));
        pp_st_u32(((0x8012E700u + (u32)(a) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
        (b = (s16)(pp_ld_s16((r + 18 /*PlayerRec.b*/))));
        pp_st_u32(((0x8012E700u + (u32)(b) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
        (c = (s16)(pp_ld_s16((r + 30 /*PlayerRec.c*/))));
        pp_st_u32(((0x8012E700u + (u32)(c) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
        (d = (s16)(pp_ld_s16((r + 34 /*PlayerRec.d*/))));
        pp_st_u32(((0x8012E700u + (u32)(d) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
        (e = (s16)(pp_ld_s16((r + 38 /*PlayerRec.e*/))));
        pp_st_u32(((0x8012E700u + (u32)(e) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
        (f = (s16)(pp_ld_s16((r + 42 /*PlayerRec.f*/))));
        pp_st_u32(((0x8012E700u + (u32)(f) * 68u) + 60 /*ModelSlot.v3C*/), pp_ld_u32(val));
    }
}

PPRet pp_thunk_func_80092FE0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80092FE0((s16)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092FE0 = { "func_80092FE0", 0x80092FE0u, "ii", 'v', 32, pp_thunk_func_80092FE0, 'g' };
