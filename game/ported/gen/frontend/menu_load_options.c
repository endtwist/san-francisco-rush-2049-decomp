/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_load_options
 *   ROM addr : 0x800CE1EC   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_load_options.c (byte-matched; lock src/blob/menu_load_options.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_load_options.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_load_options(u32 car, u32 a, u32 b, u32 dir);

/* menu_load_options @ 0x800CE1EC: mechanically ported by port.py */
void pp_menu_load_options(u32 car, u32 a, u32 b, u32 dir)
{
    PP_FRAME(_fp, 24);
    {
        u32 other;
        f32 len;
        f32 mag;
        s32 i;
        if ((car == a))
            {
                (other = (u32)(b));
            }
        else
            {
                (other = (u32)(a));
            }
        (len = (f32)((((pp_ld_f32((dir + (u32)(0) * 4u)) * pp_ld_f32((dir + (u32)(0) * 4u))) + (pp_ld_f32((dir + (u32)(1) * 4u)) * pp_ld_f32((dir + (u32)(1) * 4u)))) + (pp_ld_f32((dir + (u32)(2) * 4u)) * pp_ld_f32((dir + (u32)(2) * 4u))))));
        if ((len < pp_ld_f32(0x801240FCu)))
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32(0x80124100u));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x0.0p+0f);
            }
        else
            {
                (len = (f32)((pp_ld_f32(0x80124104u) / sqrtf(len))));
                for ((i = (s32)(0)); (i < 3); (i++))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(i) * 4u), (pp_ld_f32((dir + (u32)(i) * 4u)) * len));
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((car + 1952 /*.unk7A0*/) + (u32)(0) * 12u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(0) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(1) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
        pp_st_f32(((car + 292 /*.unk124*/) + (u32)(2) * 4u), (pp_ld_f32(((car + 292 /*.unk124*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((other + 1952 /*.unk7A0*/) + (u32)(0) * 12u))));
        pp_st_f32(((other + 292 /*.unk124*/) + (u32)(0) * 4u), (pp_ld_f32(((other + 292 /*.unk124*/) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
        pp_st_f32(((other + 292 /*.unk124*/) + (u32)(1) * 4u), (pp_ld_f32(((other + 292 /*.unk124*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
        pp_st_f32(((other + 292 /*.unk124*/) + (u32)(2) * 4u), (pp_ld_f32(((other + 292 /*.unk124*/) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
    }
}

PPRet pp_thunk_menu_load_options(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_load_options((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_menu_load_options = { "menu_load_options", 0x800CE1ECu, "iiii", 'v', 32, pp_thunk_menu_load_options, 'g' };
