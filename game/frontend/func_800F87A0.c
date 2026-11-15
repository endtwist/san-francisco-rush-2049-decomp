/* OVERRIDE (hand fix of the chosen candidate) — wave2/loop.
 *   function : func_800F87A0   ROM addr 0x800F87A0   size 968 bytes
 *   source   : candidate 0 (SFRush2049-decomp cloud/work/s20261004/B/g87A0/group.c,
 *              attempt, not byte-matched; port.py 1.1 c17a3b7533, sliced) with ONE fix.
 *   fix      : the candidate called audio_distance_atten 0x800B5F4C with no argument;
 *              the ROM port reads a0 (0x800B5F50 andi t6,a0,0x400: sound 0x28 vs 0x27).
 *              The ROM loads a0 = *(s32 *)0x80149784 (the button word) at
 *              0x800F8ABC/0x800F8AC0 and leaves it untouched up to both calls
 *              (0x800F8AD0 jal, delay slot nop; 0x800F8B1C jal, delay slot nop; the
 *              only instructions between are andi t7/t6 on a0). So both calls pass
 *              `buttons` (the candidate's local holding that word). Without it the
 *              1024 (left) path played sound 0x27 instead of 0x28.
 *              Found by tools/port/regcheck.py (CALLSIG fewer args; docs/073 sec. 13).
 *   validation: gamecore/wave2/loop/test.sh — the batch's capture cases plus the designed
 *              lines of test/cases_designed.txt (button word 0x400 / 0x800, ROM-vs-C).
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle). */
#include "pp_rt.h"

void pp_func_800F87A0(void);

/* func_800F87A0 @ 0x800F87A0: mechanically ported by port.py */
void pp_func_800F87A0(void)
{
    {
        u32 msg;
        s32 buttons;
        (buttons = (s32)(pp_ld_s32(0x8015694Cu)));
        if ((buttons & 3))
            {
                pp_call_v(0x800B5FC4u, "i", "resource_type_select", 1, pp_ai((u32)(buttons)));
                switch (pp_ld_s32(0x801391E0u))
                    {
                        case 0:
                            pp_call_v(0x800F857Cu, "i", "func_800F857C", 1, pp_ai((u32)(2)));
                        break;
                        case 1:
                            if ((pp_ld_s32(0x8014A110u) == 2))
                                {
                                    ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                                    pp_st_u8((((msg = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)))) + 2 /*.unk2*/), ((u8)(1)));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801427A8u)), pp_ai((u32)(((u32)(msg)))), pp_ai((u32)(0))));
                                    pp_call_v(0x800B912Cu, "i", "func_800B912C", 1, pp_ai((u32)(((s32)(pp_ld_s8(0x8014978Cu))))));
                                    while ((pp_ld_u32(0x801391F0u) != ((u32)(0))))
                                        {
                                            pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(pp_ld_u32(0x801391F0u))), pp_ai((u32)(1)));
                                        }
                                    pp_call_v(0x800B0580u, "", "func_800B0580", 0);
                                    pp_st_s16(0x80151AD0u, ((s16)(1)));
                                    ((s32)pp_call_i(0x800A6BE4u, "i", "wheel_render_full", 1, pp_ai((u32)(1))));
                                    if ((pp_ld_s32(0x801541A4u) != 0))
                                        {
                                            pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x801541A4u))));
                                            pp_st_s32(0x801541A4u, 0);
                                        }
                                    pp_call_v(0x800F8754u, "", "audio_update_d", 0);
                                    pp_st_s32(0x801174BCu, 262144);
                                    pp_st_s32(0x801174B8u, 4);
                                }
                            else
                                {
                                    pp_call_v(0x800F8754u, "", "audio_update_d", 0);
                                    pp_st_u8(0x80114650u, ((u8)(1)));
                                    ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                                    pp_st_u8((((msg = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)))) + 2 /*.unk2*/), ((u8)(7)));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                                    ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801427A8u)), pp_ai((u32)(((u32)(msg)))), pp_ai((u32)(0))));
                                    pp_call_v(0x800D5A04u, "", "func_800D5A04", 0);
                                }
                        break;
                        case 2:
                            case 3:
                                case 4:
                                    case 5:
                                        case 6:
                                            ((s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(1))));
                        pp_st_u8((((msg = (u32)(pp_call_i(0x80091B00u, "", "func_80091B00", 0)))) + 2 /*.unk2*/), ((u8)(1)));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x80142728u)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)(0))));
                        ((s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai((u32)(0x801427A8u)), pp_ai((u32)(((u32)(msg)))), pp_ai((u32)(0))));
                        pp_call_v(0x800B912Cu, "i", "func_800B912C", 1, pp_ai((u32)(((s32)(pp_ld_s8(0x8014978Cu))))));
                        while ((pp_ld_u32(0x801391F0u) != ((u32)(0))))
                            {
                                pp_call_v(0x8009079Cu, "ii", "entity_transform_apply", 2, pp_ai((u32)(pp_ld_u32(0x801391F0u))), pp_ai((u32)(1)));
                            }
                        pp_call_v(0x800B0580u, "", "func_800B0580", 0);
                        pp_st_s16(0x80151AD0u, ((s16)(1)));
                        ((s32)pp_call_i(0x800A6BE4u, "i", "wheel_render_full", 1, pp_ai((u32)(1))));
                        if ((pp_ld_s32(0x801541A4u) != 0))
                            {
                                pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(pp_ld_s32(0x801541A4u))));
                                pp_st_s32(0x801541A4u, 0);
                            }
                        if ((pp_ld_s32(0x801391E0u) == 2))
                            {
                                pp_st_s32(0x801174BCu, 64);
                            }
                        else
                            if ((pp_ld_s32(0x801391E0u) == 3))
                                {
                                    pp_st_s32(0x801174BCu, 128);
                                }
                            else
                                if ((pp_ld_s32(0x801391E0u) == 4))
                                    {
                                        pp_st_s32(0x801174BCu, 256);
                                    }
                                else
                                    if ((pp_ld_s32(0x801391E0u) == 5))
                                        {
                                            pp_st_s32(0x801174BCu, 16384);
                                        }
                                    else
                                        if ((pp_ld_s32(0x801391E0u) == 6))
                                            {
                                                pp_st_s32(0x801174BCu, 16);
                                            }
                        pp_call_v(0x800F8754u, "", "audio_update_d", 0);
                        pp_st_s32(0x801174B8u, 4);
                        break;
                    }
            }
        else
            {
                (buttons = (s32)(pp_ld_s32(0x80149784u)));
                if ((buttons & 1024))
                    {
                        pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(buttons)));   /* ROM: a0 = *(s32 *)0x80149784 */
                        do
                            {
                                if ((({ u32 _t1 = 0x801391E0u; s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o - 1); pp_st_s32(_t1, _n); _n; }) < 0))
                                    {
                                        pp_st_s32(0x801391E0u, 6);
                                    }
                            }
                        while ((((s32)pp_call_i(0x800F84B0u, "i", "func_800F84B0", 1, pp_ai((u32)(pp_ld_s32(0x801391E0u))))) == 0));
                    }
                else
                    if ((buttons & 2048))
                        {
                            pp_call_v(0x800B5F4Cu, "i", "audio_distance_atten", 1, pp_ai((u32)(buttons)));   /* ROM: a0 = *(s32 *)0x80149784 */
                            do
                                {
                                    if ((({ u32 _t2 = 0x801391E0u; s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _n; }) >= 7))
                                        {
                                            pp_st_s32(0x801391E0u, 0);
                                        }
                                }
                            while ((((s32)pp_call_i(0x800F84B0u, "i", "func_800F84B0", 1, pp_ai((u32)(pp_ld_s32(0x801391E0u))))) == 0));
                        }
            }
    }
}

PPRet pp_thunk_func_800F87A0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F87A0();
    return r;
}
const PPPortInfo pp_info_func_800F87A0 = { "func_800F87A0", 0x800F87A0u, "", 'v', 32, pp_thunk_func_800F87A0, 'o' };
