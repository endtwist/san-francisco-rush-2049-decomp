/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EC270
 *   ROM addr : 0x800EC270   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800EC270.c (byte-matched; lock src/blob/func_800EC270.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800EC270.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800EC270(u32 a, u32 b);

/* NOTE: static local D_801161D0 mapped to its address */

/* func_800EC270 @ 0x800EC270: mechanically ported by port.py */
void pp_func_800EC270(u32 a, u32 b)
{
    {
        pp_st_s16((b + 824 /*.unk338*/), ((s16)(0)));
        pp_st_f32((b + 788 /*.unk314*/), 0x0.0p+0f);
        pp_st_f32((b + 792 /*.unk318*/), 0x0.0p+0f);
        pp_st_f32((b + 820 /*.unk334*/), pp_ld_f32(0x801543CCu));
        pp_st_s16((b + 826 /*.unk33A*/), ((s16)((-1))));
        if ((((s32)(pp_ld_s8((a + 1996 /*.unk7CC*/)))) == 1))
            {
                pp_st_s16((b + 828 /*.unk33C*/), ((s16)(pp_ld_s32(0x801161D0u))));
                pp_st_s16((b + 830 /*.unk33E*/), ((s16)(pp_ld_s32(0x801161D0u))));
                ({ u32 _t1 = 0x801161D0u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                if ((pp_ld_s32(0x801161D0u) >= 4))
                    {
                        pp_st_s32(0x801161D0u, 0);
                    }
            }
        else
            {
                pp_st_s16((b + 828 /*.unk33C*/), ((s16)(0)));
            }
        if ((((s32)(pp_ld_s16(0x80151CEEu))) == 0))
            {
                pp_st_s8((a + 2012 /*.unk7DC*/), ((s8)(1)));
            }
        pp_st_s16((b + 250 /*.unkFA*/), ((s16)((-1))));
        pp_st_s16((b + 252 /*.unkFC*/), ((s16)(0)));
        pp_st_s16((b + 254 /*.unkFE*/), ((s16)(0)));
    }
}

PPRet pp_thunk_func_800EC270(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EC270((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EC270 = { "func_800EC270", 0x800EC270u, "ii", 'v', 32, pp_thunk_func_800EC270, 'g' };
