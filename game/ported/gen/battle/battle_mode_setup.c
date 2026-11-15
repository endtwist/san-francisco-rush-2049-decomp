/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : battle_mode_setup
 *   ROM addr : 0x800D4EF4   size: 348 bytes   image: game (0x80086A50)
 *   subsystem: battle
 *   source   : SFRush2049-decomp/src/blob/battle_mode_setup.c (byte-matched; lock src/blob/battle_mode_setup.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/battle_mode_setup.c (see docs/058). */
#include "pp_rt.h"

void pp_battle_mode_setup(f32 time);

/* battle_mode_setup @ 0x800D4EF4: mechanically ported by port.py */
void pp_battle_mode_setup(f32 time)
{
    PP_FRAME(_fp, 16);
    {
        u32 m;
        s32 i;
        f32 deltime;
        for ((i = (s32)(0)); (i < 6); (i++))
            {
                (m = (u32)((0x8014A250u + (u32)(i) * 2056u)));
                if ((((s32)(pp_ld_s16((m + 1992 /*MODELDAT.in_game*/)))) && (((s32)(pp_ld_s8(((0x80152818u + (u32)(i) * 952u) + 857 /*CAR_DATA.state*/)))) < 2)))
                    {
                        (deltime = (f32)((((time - pp_ld_f32((m + 1812 /*MODELDAT.lasttime*/)))) * pp_ld_f32((m + 2036 /*MODELDAT.time_fudge*/)))));
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(0) * 4u)) * deltime));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(1) * 4u)) * deltime));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 544 /*MODELDAT.RWV*/) + (u32)(2) * 4u)) * deltime));
                        pp_st_f32(((m + 1940 /*MODELDAT.reckonRWR*/) + (u32)(0) * 4u), (pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
                        pp_st_f32(((m + 1940 /*MODELDAT.reckonRWR*/) + (u32)(1) * 4u), (pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
                        pp_st_f32(((m + 1940 /*MODELDAT.reckonRWR*/) + (u32)(2) * 4u), (pp_ld_f32(((m + 556 /*MODELDAT.RWR*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
                        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai((u32)(((u32)((m + 748 /*MODELDAT.UV*/))))), pp_ai((u32)(((u32)((m + 1952 /*MODELDAT.reckonUV*/))))));
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(0) * 4u)) * deltime));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(1) * 4u)) * deltime));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((m + 76 /*MODELDAT.W*/) + (u32)(2) * 4u)) * deltime));
                        pp_call_v(0x800D03DCu, "ii", "sound_position_set", 2, pp_ai((u32)((_fp + 0))), pp_ai((u32)(((u32)((m + 1952 /*MODELDAT.reckonUV*/))))));
                    }
            }
    }
}

PPRet pp_thunk_battle_mode_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_battle_mode_setup((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_battle_mode_setup = { "battle_mode_setup", 0x800D4EF4u, "f", 'v', 32, pp_thunk_battle_mode_setup, 'g' };
