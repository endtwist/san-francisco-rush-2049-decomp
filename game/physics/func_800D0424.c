/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0424
 *   ROM addr : 0x800D0424   size: 996 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800D0424.c (byte-matched; lock src/blob/func_800D0424.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0424.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D0424(u32 m);

/* func_800D0424 @ 0x800D0424: mechanically ported by port.py */
void pp_func_800D0424(u32 m)
{
    PP_FRAME(_fp, 72);
    {
        u32 bp;
        u32 rwp;
        f32 movef;
        f32 mover;
        f32 rollang;
        s32 i;
        ((pp_st_f32(((m + 568 /*MODELDAT.lastRWR*/) + (u32)(0) * 4u), pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u))), pp_st_f32(((m + 568 /*MODELDAT.lastRWR*/) + (u32)(1) * 4u), pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u)))), pp_st_f32(((m + 568 /*MODELDAT.lastRWR*/) + (u32)(2) * 4u), pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u))));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((m + 40 /*MODELDAT.A*/))), pp_ai((u32)((m + 532 /*MODELDAT.RWA*/))), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((m + 64 /*MODELDAT.V*/))), pp_ai((u32)((m + 544 /*MODELDAT.RWV*/))), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(0) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(1) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(2) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u))));
        pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u))));
        pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(0) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(1) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(2) * 4u)) * pp_ld_f32((m + 1588 /*MODELDAT.dt*/))));
        if ((pp_ld_s32(0x8014A110u) == 4))
            {
                pp_st_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(0) * 4u))));
                pp_st_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(1) * 4u))));
                pp_st_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((m + 736 /*MODELDAT.angle*/) + (u32)(2) * 4u))));
            }
        pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((m + 748 /*MODELDAT.UV*/))))));
        if ((((pp_ld_s32((m + 1808 /*MODELDAT.frame*/)) & 1023)) == 1023))
            {
                if ((((s32)(pp_ld_s8(0x801427A1u))) != 0))
                    {
                        pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai((u32)(((u32)(m)))));
                    }
                else
                    {
                        (movef = (f32)(pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))))));
                        ({ u32 _t1 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(movef))); });
                        ({ u32 _t2 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(movef))); });
                        ({ u32 _t3 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(movef))); });
                        (movef = (f32)(pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(1) * 12u))))));
                        ({ u32 _t4 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(1) * 12u) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)(movef))); });
                        ({ u32 _t5 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(1) * 12u) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)(movef))); });
                        ({ u32 _t6 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(1) * 12u) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) * (f32)(movef))); });
                        (movef = (f32)(pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(2) * 12u))))));
                        ({ u32 _t7 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(2) * 12u) + (u32)(0) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) * (f32)(movef))); });
                        ({ u32 _t8 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(2) * 12u) + (u32)(1) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) * (f32)(movef))); });
                        ({ u32 _t9 = ((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(2) * 12u) + (u32)(2) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) * (f32)(movef))); });
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((m + 544 /*MODELDAT.RWV*/))), pp_ai((u32)((m + 64 /*MODELDAT.V*/))), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), 0x0.0p+0f);
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (movef = (f32)((pp_ld_f32(((m + 1500 /*MODELDAT.tpcomp*/) + (u32)(i) * 4u)) - 0x1.0000000000000p-1f)));
                if ((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) < movef))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), movef);
                        pp_st_f32(((m + 1500 /*MODELDAT.tpcomp*/) + (u32)(i) * 4u), 0x1.0000000000000p-1f);
                    }
            }
        if ((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) > 0x0.0p+0f))
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x0.0p+0f);
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
                pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u))));
                pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u))));
                pp_st_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u))));
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (rwp = (u32)(((m + 580 /*MODELDAT.TIRERWR*/) + (u32)(i) * 12u)));
                (bp = (u32)(((pp_ld_u32((m + 0 /*MODELDAT.car*/)) + 112 /*.TIRER*/) + (u32)(i) * 12u)));
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32((bp + (u32)(0) * 4u)));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((bp + (u32)(1) * 4u)) + pp_ld_f32(((m + 1500 /*MODELDAT.tpcomp*/) + (u32)(i) * 4u))));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), pp_ld_f32((bp + (u32)(2) * 4u)));
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)(rwp)), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
                pp_st_f32((rwp + (u32)(0) * 4u), (pp_ld_f32((rwp + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u))));
                pp_st_f32((rwp + (u32)(1) * 4u), (pp_ld_f32((rwp + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u))));
                pp_st_f32((rwp + (u32)(2) * 4u), (pp_ld_f32((rwp + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u))));
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                (bp = (u32)(((m + 244 /*MODELDAT.BODYR*/) + (u32)(i) * 12u)));
                (rwp = (u32)(((m + 628 /*MODELDAT.BODYRWR*/) + (u32)(i) * 12u)));
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(bp)), pp_ai((u32)(rwp)), pp_ai((u32)((((m + 748 /*MODELDAT.UV*/) + 0 /*.fpuvs*/) + (u32)(0) * 12u))));
                pp_st_f32((rwp + (u32)(0) * 4u), (pp_ld_f32((rwp + (u32)(0) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u))));
                pp_st_f32((rwp + (u32)(1) * 4u), (pp_ld_f32((rwp + (u32)(1) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u))));
                pp_st_f32((rwp + (u32)(2) * 4u), (pp_ld_f32((rwp + (u32)(2) * 4u)) + pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u))));
            }
    }
}

PPRet pp_thunk_func_800D0424(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0424((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0424 = { "func_800D0424", 0x800D0424u, "i", 'v', 32, pp_thunk_func_800D0424, 'g' };
