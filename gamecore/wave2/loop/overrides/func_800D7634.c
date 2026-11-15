/* OVERRIDE (hand fix of the generated port) — wave2/loop.
 *   function : func_800D7634   ROM addr 0x800D7634   size 1804 bytes
 *   source   : gen/func_800D7634.c (port.py of src/blob/groups/credits_scroll_grp/gr3_e.c, a draft candidate)
 *   what was wrong (cleanup lane C3, docs/124): five disagreements with the ROM, none reached by a captured
 *     state (no capture holds the audio options screen with a pad input on it):
 *     1. speed_set (0x800C9210, IPA f20,f22,s1,s2): the draft passed (s1, s2, level, rate) in "iiff" order, so
 *        the level / rate floats and the two flags went to the wrong registers (the message the callee queues
 *        at 0x80142DF4.. differed); every caller now passes "ffii" like the other ports of its callers.
 *     2. the left/right arm of row 0 adjusts the byte 0x80146108 + 13 (0x800D79D8 lb t6, 13(v1)), not + 0.
 *     3. the left/right arm of row 3 toggles 0x80146108 + 15 = 0x80146117 (0x800D7BEC lb v0, 15(v1)); the draft
 *        computed 0x8014000D + 24840 + 15 = 0x80146124.
 *     4. the attract-class pad branch sets a1 = 0x80156958 (0x800D7690/94), not 0x8015695C (no observable
 *        effect: a1 only reaches 0x800D71D0, which ignores it). The calls of 0x800D71D0 and 0x800D6E00 now use
 *        their registry signatures ("" and "i"): the extra ROM argument registers are overwritten by the
 *        callees before any read (0x800D71D0 -> 0x800D6E7C sets a0 / a1 at 0x800D6E8C; 0x800D6E00 sets a1 at
 *        0x800D6E14), which closes the last two regcheck CALLSIG allow-list lines of this function.
 *     5. func_800D6160 (music start) takes its one parameter in t0 (IPA map 800D6160 t0); the ROM sets t0 = 0
 *        (delay slot of the jal, 0x800D783C / 7964 / 7BDC); the draft passed (6, 0) as two arguments, so t0 = 6
 *        and the callee took its "mode != 0" arm (rate 1.0 instead of 0x801241A8).
 *   Designed lines (gamecore/wave2/loop/test/cases_gate_harvest_cC3.txt) FAILed on 1-3 and 5 before and PASS after.
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

void pp_func_800D7634(void);

/* func_800D7634 @ 0x800D7634: mechanically ported by port.py */
void pp_func_800D7634(void)
{
    {
        s32 spF4;
        f32 spF0;
        f32 spEC;
        s32 spE8;
        s32 spE4;
        s32 spD4;
        s32 sp74;
        u32 var_a1;
        s32 temp_t8;
        s32 temp_v0;
        s32 temp_v0_2;
        s32 var_a0;
        s32 var_a0_2;
        s32 var_a2;
        s32 var_a3;
        s32 var_v1;
        u32 temp_v1_2;
        u32 temp_v1;
        if ((pp_ld_s32(0x801174B4u) & 2080636926))
            {
                (var_a1 = (u32)(0x80156958u));
                (var_a0 = (s32)(pp_ld_s32(0x8015694Cu)));
                (spEC = (f32)(pp_ld_f32((0x80156958u + 0 /*.unk0*/))));
                (spF0 = (f32)(pp_ld_f32(0x8015695Cu)));
            }
        else
            {
                (var_a1 = (u32)((0x80156958u + 0 /*.unk0*/)));
                (temp_v1 = (u32)(((u32)(((u32)((((u32)(((u32)((0x80156958u + 0 /*.unk0*/)))) + (u32)(((pp_ld_s32(0x8015698Cu) * 8))) * 1u))))))));
                (var_a0 = (s32)(pp_ld_s32((0x80156998u + (u32)(pp_ld_s32(0x8015698Cu)) * 4u))));
                (spEC = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((0)) * 1u)))))));
                (spF0 = (f32)(pp_ld_f32(((u32)((((u32)(((u32)(temp_v1))) + (u32)((4)) * 1u)))))));
            }
        if ((((s32)(pp_ld_s8(0x8011062Cu))) == 0))
            {
                (spF4 = (s32)(var_a0));
                pp_call_v(0x800D71D0u, "", "drone_pathfind_main", 0);   /* ROM: a0 = pad word, a1 = 0x80156958; the callee (and its callee 0x800D6E7C) overwrite both before any read */
            }
        if ((var_a0 & 5))
            {
                ((s32)pp_call_i(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(var_a0))));
                pp_st_s32(0x8011063Cu, 2);
            }
        else
            if ((var_a0 & 2))
                {
                    if (((((pp_ld_s32(0x80110638u) != 0)) && ((pp_ld_s32(0x80110638u) != 1))) && ((pp_ld_s32(0x80110638u) == 2))))
                        {
                            ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                            (temp_v0 = (s32)(((s32)pp_call_i(0x80091B00u, "", "func_80091B00", 0))));
                            (spD4 = (s32)(temp_v0));
                            pp_st_s8(((u32)((((u32)(((u32)(temp_v0))) + (u32)((2)) * 1u)))), ((s8)(1)));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                            ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(spD4)))), pp_ai((u32)(0))));
                            pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241D4u)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                            if ((pp_ld_s32(0x80110640u) < 12))
                                {
                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                }
                            else
                                if ((pp_ld_s32(0x80110640u) == 12))
                                    {
                                        if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                            {
                                                pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                            }
                                        else
                                            {
                                                pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(0)));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                            }
                                    }
                        }
                }
            else
                if ((var_a0 & 3072))
                    {
                        (var_a2 = (s32)(1));
                        if ((var_a0 & 1024))
                            {
                                (var_a2 = (s32)((-1)));
                            }
                        (spE8 = (s32)(var_a2));
                        ((s32)pp_call_i(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(var_a0))));
                        (var_v1 = (s32)(pp_ld_s32(0x80110638u)));
                        do
                            {
                                (temp_t8 = (s32)((var_v1 + var_a2)));
                                pp_st_s32(0x80110638u, temp_t8);
                                (var_v1 = (s32)(temp_t8));
                                if ((temp_t8 >= 4))
                                    {
                                        pp_st_s32(0x80110638u, 0);
                                        (var_v1 = (s32)(0));
                                    }
                                else
                                    if ((var_v1 < 0))
                                        {
                                            pp_st_s32(0x80110638u, 3);
                                            (var_v1 = (s32)(3));
                                        }
                            }
                        while ((1 == 0));
                        if ((((var_v1 == 1)) || ((var_v1 == 2))))
                            {
                                pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241D8u)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                                if ((pp_ld_s32(0x80110640u) < 12))
                                    {
                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                    }
                                else
                                    if ((pp_ld_s32(0x80110640u) == 12))
                                        {
                                            if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                                {
                                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                                }
                                            else
                                                {
                                                    pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(0)));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                                }
                                        }
                            }
                    }
                else
                    if ((var_a0 & 12288))
                        {
                            (var_a3 = (s32)(1));
                            if ((var_a0 & 4096))
                                {
                                    (var_a3 = (s32)((-1)));
                                }
                            (spE4 = (s32)(var_a3));
                            ((s32)pp_call_i(0x800B5F88u, "i", "audio_doppler", 1, pp_ai((u32)(var_a0))));
                            switch (pp_ld_s32(0x80110638u))
                                {
                                    case 0:
                                        pp_st_u8((0x80146108u + 13u), ((u8)((((s32)(((s8)(pp_ld_u8((0x80146108u + 13u)))))) + var_a3))));
                                    if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 13u)))))) >= 11))
                                        {
                                            pp_st_u8((0x80146108u + 13u), ((u8)(0)));
                                        }
                                    else
                                        if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 13u)))))) < 0))
                                            {
                                                pp_st_u8((0x80146108u + 13u), ((u8)(10)));
                                            }
                                    pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 13u)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241DCu)), pp_ai((u32)(0)), pp_ai((u32)(1)));
                                    break;
                                    case 1:
                                        pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) + var_a3))));
                                    if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) >= 11))
                                        {
                                            pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)(0)));
                                        }
                                    else
                                        if ((((s32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) < 0))
                                            {
                                                pp_st_u8((0x80146108u + 12 /*.unk0C*/), ((u8)(10)));
                                            }
                                    pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241E0u)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                                    break;
                                    case 2:
                                        (spE4 = (s32)(var_a3));
                                    ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)(((u32)((((u32)(0))))))), pp_ai((u32)(1))));
                                    (temp_v0_2 = (s32)(((s32)pp_call_i(0x80091B00u, "", "func_80091B00", 0))));
                                    (sp74 = (s32)(temp_v0_2));
                                    pp_st_s8(((u32)((((u32)(((u32)(temp_v0_2))) + (u32)((2)) * 1u)))), ((s8)(1)));
                                    (spE4 = (s32)(var_a3));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x80142728u)))), pp_ai((u32)((((u32)(0))))), pp_ai((u32)(0))));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(((u32)(0x801427A8u)))), pp_ai((u32)(((u32)(sp74)))), pp_ai((u32)(0))));
                                    (var_a0_2 = (s32)((pp_ld_s32(0x80110640u) + var_a3)));
                                    pp_st_s32(0x80110640u, var_a0_2);
                                    if ((var_a0_2 >= 14))
                                        {
                                            pp_st_s32(0x80110640u, 0);
                                            (var_a0_2 = (s32)(0));
                                        }
                                    else
                                        if ((var_a0_2 < 0))
                                            {
                                                (var_a0_2 = (s32)(13));
                                                pp_st_s32(0x80110640u, 13);
                                            }
                                    pp_st_s32(0x80110644u, var_a0_2);
                                    pp_st_u8((0x80146108u + 14 /*.unk0E*/), ((u8)(var_a0_2)));
                                    pp_call_v(0x800C9210u, "ffii", "speed_set", 4, pp_af((((f32)(((s8)(pp_ld_u8((0x80146108u + 12 /*.unk0C*/)))))) / 0x1.4000000000000p+3f)), pp_af(pp_ld_f32(0x801241E4u)), pp_ai((u32)(1)), pp_ai((u32)(0)));
                                    if ((pp_ld_s32(0x80110640u) < 12))
                                        {
                                            pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(pp_ld_s32(0x80110640u))), pp_ai((u32)(1)));
                                        }
                                    else
                                        if ((pp_ld_s32(0x80110640u) == 12))
                                            {
                                                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                                                    {
                                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)(6)), pp_ai((u32)(1)));
                                                    }
                                                else
                                                    {
                                                        pp_call_v(0x800D6160u, "i", "func_800D6160", 1, pp_ai((u32)(0)));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                                    }
                                            }
                                    break;
                                    case 3:
                                        pp_st_s8((0x80146108u + 15u), ((s8)(((((s32)(pp_ld_s8((0x80146108u + 15u)))) == 0)))));
                                    pp_call_v(0x800D6E00u, "i", "func_800D6E00", 1, pp_ai((u32)(((s32)(pp_ld_s8((0x80146108u + 15u)))))));   /* ROM: a1 = 3, overwritten by the callee before any read */
                                    break;
                                }
                        }
        ((s32)pp_call_i(0x800D6914u, "", "func_800D6914", 0));
        if ((pp_ld_s32(0x801174B4u) & 8126464))
            {
                (temp_v1_2 = (u32)(((u32)(((u32)(((pp_ld_s32(0x8015698Cu) * 16))) * 1u + (u32)(0x80156CF0u))))));
                if ((((((s32)(pp_ld_s8(temp_v1_2))) == 0)) != ((s32)(pp_ld_s8(0x8011064Cu)))))
                    {
                        pp_st_s8(0x8011064Cu, ((s8)((((s32)(pp_ld_s8(temp_v1_2))) == 0))));
                        ((s32)pp_call_i(0x800D67C0u, "", "credits_scroll", 0));
                    }
            }
        if ((((s32)(((s8)(pp_ld_u8(0x80157244u))))) != 0))
            {
                ((s32)pp_call_i(0x800D6698u, "", "credits_screen", 0));
                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_st_s32(0x801174B8u, 4);
                        return;
                    }
                ((s32)pp_call_i(0x800B4FB0u, "i", "func_800B4FB0", 1, pp_ai((u32)(1))));
                return;
            }
        if ((pp_ld_s32(0x8011063Cu) != 0))
            {
                ((s32)pp_call_i(0x800D6698u, "", "credits_screen", 0));
                if ((pp_ld_s32(0x801174B4u) & 2080636926))
                    {
                        pp_st_s32(0x801174B8u, 16);
                        return;
                    }
                ((s32)pp_call_i(0x800B4FB0u, "i", "func_800B4FB0", 1, pp_ai((u32)(1))));
            }
    }
}

PPRet pp_thunk_func_800D7634(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D7634();
    return r;
}
const PPPortInfo pp_info_func_800D7634 = { "func_800D7634", 0x800D7634u, "", 'v', 32, pp_thunk_func_800D7634, 'g' };
