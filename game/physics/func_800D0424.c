/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0424
 *   ROM addr : 0x800D0424   size: 996 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800D0424.c (byte-matched; lock src/blob/func_800D0424.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800D0424.c (see docs/058). */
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
        pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 0 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u)), pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 1 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u)), pp_st_f32(m + 568 /*MODELDAT.lastRWR*/ + 2 * 4u, pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(m + 40 /*MODELDAT.A*/), pp_ai(m + 532 /*MODELDAT.RWA*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(m + 64 /*MODELDAT.V*/), pp_ai(m + 544 /*MODELDAT.RWV*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 544 /*MODELDAT.RWV*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
        pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 0 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 1 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(m + 76 /*MODELDAT.W*/ + 2 * 4u) * pp_ld_f32(m + 1588 /*MODELDAT.dt*/));
        if (pp_ld_s32(0x8014A110u) == 4)
            {
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 0 * 4u));
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 1 * 4u));
                pp_st_f32(m + 736 /*MODELDAT.angle*/ + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(m + 736 /*MODELDAT.angle*/ + 2 * 4u));
            }
        pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai(_fp + 0), pp_ai(m + 748 /*MODELDAT.UV*/));
        if ((pp_ld_s32(m + 1808 /*MODELDAT.frame*/) & 1023) == 1023)
            {
                if (pp_ld_s8(0x801427A1u) != 0)
                    {
                        pp_call_v(0x800CF290u, "i", "menu_video_settings", 1, pp_ai(m));
                    }
                else
                    {
                        movef = pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u + 2 * 4u) * movef);
                        movef = pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 1 * 12u + 2 * 4u) * movef);
                        movef = pp_call_f(0x8008B424u, "i", "func_8008B424", 1, pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u));
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 0 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 0 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 1 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 1 * 4u) * movef);
                        pp_st_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 2 * 4u, pp_ld_f32(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 2 * 12u + 2 * 4u) * movef);
                    }
            }
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(m + 544 /*MODELDAT.RWV*/), pp_ai(m + 64 /*MODELDAT.V*/), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
        pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
        for (i = 0; i < 4; i++)
            {
                movef = pp_ld_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u) - 0.5f;
                if (pp_ld_f32(_fp + 0 + 1 * 4u) < movef)
                    {
                        pp_st_f32(_fp + 0 + 1 * 4u, movef);
                        pp_st_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u, 0.5f);
                    }
            }
        if (pp_ld_f32(_fp + 0 + 1 * 4u) > 0.0f)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
        for (i = 0; i < 4; i++)
            {
                rwp = m + 580 /*MODELDAT.TIRERWR*/ + (u32)i * 12u;
                bp = pp_ld_u32(m + 0 /*MODELDAT.car*/) + 112 /*.TIRER*/ + (u32)i * 12u;
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(bp + 0 * 4u));
                pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(bp + 1 * 4u) + pp_ld_f32(m + 1500 /*MODELDAT.tpcomp*/ + (u32)i * 4u));
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(bp + 2 * 4u));
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(rwp), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(rwp + 0 * 4u, pp_ld_f32(rwp + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(rwp + 1 * 4u, pp_ld_f32(rwp + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(rwp + 2 * 4u, pp_ld_f32(rwp + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
        for (i = 0; i < 4; i++)
            {
                bp = m + 244 /*MODELDAT.BODYR*/ + (u32)i * 12u;
                rwp = m + 628 /*MODELDAT.BODYRWR*/ + (u32)i * 12u;
                pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(bp), pp_ai(rwp), pp_ai(m + 748 /*MODELDAT.UV*/ + 0 /*.fpuvs*/ + 0 * 12u));
                pp_st_f32(rwp + 0 * 4u, pp_ld_f32(rwp + 0 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 0 * 4u));
                pp_st_f32(rwp + 1 * 4u, pp_ld_f32(rwp + 1 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 1 * 4u));
                pp_st_f32(rwp + 2 * 4u, pp_ld_f32(rwp + 2 * 4u) + pp_ld_f32(m + 556 /*MODELDAT.RWR*/ + 2 * 4u));
            }
    }
}

PPRet pp_thunk_func_800D0424(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D0424(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0424 = { "func_800D0424", 0x800D0424u, "i", 'v', 32, pp_thunk_func_800D0424, 'g' };
