/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0810
 *   ROM addr : 0x800D0810   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D0810.c (byte-matched; lock src/blob/func_800D0810.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0810.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D0810(u32 p);

/* func_800D0810 @ 0x800D0810: mechanically ported by port.py */
void pp_func_800D0810(u32 p)
{
    {
        s32 i;
        s32 j;
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32(((p + 292 /*State.first*/) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((p + 352 /*State.fourth*/) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((p + 364 /*State.fifth*/) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((p + 328 /*State.second*/) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32(((p + 340 /*State.third*/) + (u32)(i) * 4u), 0x0.0p+0f);
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_s32(((p + 928 /*State.state*/) + (u32)(i) * 4u), pp_ld_s32(0x80124EECu));
                (j = (s32)(0));
                do
                    {
                        (j++);
                        pp_st_f32((((p + 196 /*State.matrix*/) + (u32)(i) * 12u) + (u32)((j - 1)) * 4u), 0x0.0p+0f);
                    }
                while ((j < 3));
            }
    }
}

PPRet pp_thunk_func_800D0810(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0810((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0810 = { "func_800D0810", 0x800D0810u, "i", 'v', 32, pp_thunk_func_800D0810, 'g' };
