/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; game/tests/oracle_ui/STATUS.md)
 *   function : replay_save_prompt
 *   ROM addr : 0x800DABDC   size: 1540 bytes   image: game
 *   source   : tools/port2/ui/wrap/replay_save_prompt.c : replay_save_prompt (attempt, slice)
 *   oracle   : PASS 32/32 differentials on game/tests/oracle_ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in game/frontend/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_replay_save_prompt(void);

/* replay_save_prompt @ 0x800DABDC: mechanically ported by port.py */
void pp_replay_save_prompt(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 sp9C;
        s32 var_a3;
        u32 var_v0;
        f32 temp_f20;
        f32 temp_f22;
        s16 temp_s4_3;
        u32 temp_s1;
        u32 var_s0;
        u32 var_v1;
        s32 temp_a0;
        s32 temp_s4;
        s32 temp_s4_2;
        s32 temp_t9;
        s32 temp_v0;
        s32 temp_v1;
        pp_st_s8(0x80117428u, 1);
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(13));
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        temp_s4 = 210 - (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0) * 2;
        (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
        (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
        (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
        temp_s4_2 = temp_s4 - (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
        pp_st_s16(0x80149D9Cu, 0);
        var_v1 = 0x80116D14u;
        do
            {
                temp_t9 = pp_ld_s32(var_v1);
                var_v1 = var_v1 + 1 * 4u;
                if (temp_t9 != 0)
                    {
                        pp_st_s16(0x80149D9Cu, (s16)(pp_ld_s16(0x80149D9Cu) + 1));
                    }
            }
        while (var_v1 != 0x80116D4Cu);
        if (pp_ld_s16(0x80149D9Cu) < pp_div_s32(temp_s4_2, (s32)pp_call_i(0x800B3F50u, "i", "object_bytes_sum_global", 1, pp_ai(0))))
            {
                pp_st_s16(0x80149B84u, pp_ld_s16(0x80149D9Cu));
            }
        else
            {
                pp_st_s16(0x80149B84u, (s16)pp_div_s32(temp_s4_2, (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0)));
            }
        pp_st_s16(0x80116D9Cu, 0);
        if (pp_ld_s32(0x80116D14u + (u32)pp_ld_s16(0x80116D9Cu) * 4u) == 0)
            {
                do
                    {
                        pp_st_s16(0x80116D9Cu, (s16)(pp_ld_s16(0x80116D9Cu) + 1));
                        if (pp_ld_s16(0x80116D9Cu) >= 14)
                            {
                                pp_st_s16(0x80116D9Cu, 0);
                            }
                    }
                while (pp_ld_s32(0x80116D14u + (u32)pp_ld_s16(0x80116D9Cu) * 4u) == 0);
            }
        pp_st_s16(0x80149DA2u, pp_ld_s16(0x80116D9Cu));
        pp_st_s32(0x80116DA0u, 0);
        if (pp_ld_s32(0x801174B4u) & 2080636926)
            {
                (s32)pp_call_i(0x800B8374u, "ii", "particle_lifetime_set", 2, pp_ai(0x80116D14u), pp_ai(0));
                var_s0 = 0x8011650Cu;
                sp9C = pp_ld_s32(0x80116DACu);
                do
                    {
                        temp_s1 = var_s0 + 3 * 4u;
                        if (pp_ld_s32(var_s0 + 4 * 1u) == -1)
                            {
                                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(temp_s1), pp_ai(0x8011418Cu), pp_ai(36));
                                temp_v1 = pp_ld_s32(var_s0 + 0 * 1u);
                                temp_a0 = (s32)pp_call_i(0x80092E2Cu, "iiii", "string_copy_format", 4, pp_ai((u32)pp_ld_s32(0x801164E8u + (u32)pp_ld_s32(var_s0 + 0 * 1u) * 4u)), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                                if (temp_v1 == 0 || temp_v1 == 1 || (var_a3 = 0, temp_v1 == 2))
                                    {
                                        var_a3 = 270336;
                                    }
                                temp_v0 = (s32)pp_call_i(0x8008E26Cu, "iiii", "func_8008E26C", 4, pp_ai((u32)temp_a0), pp_ai(temp_s1), pp_ai((u32)-1), pp_ai((u32)var_a3));
                                pp_st_s32(var_s0 + 4 * 1u, temp_v0);
                                pp_st_s32(0x8012E700u + (u32)(temp_v0 * 68) * 1u + 60 * 1u, sp9C);
                            }
                        var_s0 = var_s0 + 16 * 4u;
                    }
                while (var_s0 != 0x80116D0Cu);
                (s32)pp_call_i(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011650Cu + 1798 * 1u)), pp_ai((u32)(s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai(0x8012102Cu), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                (s32)pp_call_i(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011650Cu + 1862 * 1u)), pp_ai((u32)(s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai(0x80121034u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80116C58u), pp_ai(0x8011418Cu), pp_ai(36));
                temp_f20 = pp_ld_f32(0x80124238u);
                (s32)pp_call_i(0x800B5898u, "fi", "func_800B5898", 2, pp_af(temp_f20), pp_ai(0x80116C58u));
                temp_f22 = pp_ld_f32(0x8012423Cu);
                pp_st_f32(0x8011650Cu + 1908 * 1u, temp_f22);
                pp_st_f32(0x8011650Cu + 1912 * 1u, 1.0e2f);
                pp_st_f32(0x8011650Cu + 1904 * 1u, pp_ld_f32(0x80124240u));
                (s32)pp_call_i(0x8008B32Cu, "iii", "func_8008B32C", 3, pp_ai(0x80116C58u), pp_ai(0x80116C58u), pp_ai(1056964608));
                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80116C98u), pp_ai(0x8011418Cu), pp_ai(36));
                (s32)pp_call_i(0x800B5898u, "fi", "func_800B5898", 2, pp_af(temp_f20), pp_ai(0x80116C98u));
                pp_st_f32(0x8011650Cu + 1972 * 1u, temp_f22);
                pp_st_f32(0x8011650Cu + 1976 * 1u, 1.0e2f);
                pp_st_f32(0x8011650Cu + 1968 * 1u, pp_ld_f32(0x80124244u));
                (s32)pp_call_i(0x8008D870u, "iii", "func_8008D870", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011650Cu + 1990 * 1u)), pp_ai((u32)(s32)pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai(0x80121038u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80116CD8u), pp_ai(0x8011418Cu), pp_ai(36));
                (s32)pp_call_i(0x800B5898u, "fi", "func_800B5898", 2, pp_af(temp_f20), pp_ai(0x80116CD8u));
                pp_st_f32(0x8011650Cu + 2036 * 1u, 115.0f);
                pp_st_s32(0x80116CFCu + 0 * 1u, 0);
                pp_st_f32(0x8011650Cu + 2040 * 1u, 2.0e2f);
                pp_st_s32(0x80116D0Cu, 1);
                pp_st_s32(0x80116D10u, 1);
                (s32)pp_call_i(0x800B82C8u, "", "particle_velocity_set", 0);
                var_v0 = pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai(0), pp_ai(0), pp_ai(0x80116D4Cu), pp_ai(1));
            }
        else
            {
                pp_st_s8(0x80116DA8u, (s8)(pp_ld_u8(0x80156CF0u + (u32)(pp_ld_s32(2148886924u) * 16) * 1u) == 0));
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(13));
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                (s32)pp_call_i(0x800DA174u, "", "time_result_display", 0);
                temp_s4_3 = (s16)((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0) * 2 + 10);
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
                (s32)pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(11));
                (s32)pp_call_i(0x800075E0u, "iii", "osJamMesg", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));
                (s32)pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai(40), pp_ai((u32)(temp_s4_3 - 4)), pp_ai(280), pp_ai((u32)((s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0) * pp_ld_s16(0x80149B84u) + temp_s4_3 + 4)), pp_ai(176), pp_ai(0), pp_ai(0), pp_ai(0));
                var_v0 = pp_call_i(0x800B37E8u, "iiii", "sound_control", 4, pp_ai(0), pp_ai(0), pp_ai(0x80116D70u), pp_ai(1));
            }
        pp_st_s32(0x80116D98u, (s32)var_v0);
        (s32)pp_call_i(0x800B6138u, "i", "entity_audio_update", 1, pp_ai(0));
        pp_st_s8(0x80116D94u, 1);
    }
}

PPRet pp_thunk_replay_save_prompt(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_replay_save_prompt();
    return r;
}
const PPPortInfo pp_info_replay_save_prompt = { "replay_save_prompt", 0x800DABDCu, "", 'v', 32, pp_thunk_replay_save_prompt, 'g' };
