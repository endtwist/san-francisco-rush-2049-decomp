/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : random_int
 *   ROM addr : 0x800FD8DC   size: 284 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/random_int.c (byte-matched; lock src/blob/random_int.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/random_int.c (see docs/058). */
#include "pp_rt.h"

void pp_random_int(u32 car, u32 dir);

/* random_int @ 0x800FD8DC: mechanically ported by port.py */
void pp_random_int(u32 car, u32 dir)
{
    PP_FRAME(_fp, 24);
    {
        f32 mag;
        f32 len;
        s32 i;
        if ((((s32)(pp_ld_s8((car + 1600 /*.unk640*/)))) == 0))
            {
                (mag = (f32)(pp_ld_f32(0x801247FCu)));
            }
        else
            {
                (mag = (f32)(pp_ld_f32(0x80124800u)));
            }
        (len = (f32)((((pp_ld_f32((dir + (u32)(0) * 4u)) * pp_ld_f32((dir + (u32)(0) * 4u))) + (pp_ld_f32((dir + (u32)(1) * 4u)) * pp_ld_f32((dir + (u32)(1) * 4u)))) + (pp_ld_f32((dir + (u32)(2) * 4u)) * pp_ld_f32((dir + (u32)(2) * 4u))))));
        if ((len < pp_ld_f32(0x80124804u)))
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), mag);
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x0.0p+0f);
            }
        else
            {
                (len = (f32)((mag / sqrtf(len))));
                for ((i = (s32)(0)); (i < 3); (i++))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(i) * 4u), (pp_ld_f32((dir + (u32)(i) * 4u)) * len));
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((car + 1952 /*.unk7A0*/) + (u32)(0) * 12u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(0) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(1) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(2) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
    }
}

PPRet pp_thunk_random_int(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_random_int((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_random_int = { "random_int", 0x800FD8DCu, "ii", 'v', 32, pp_thunk_random_int, 'g' };
