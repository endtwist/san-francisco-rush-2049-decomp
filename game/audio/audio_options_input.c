/*
 * audio_options_input — per-frame input handler of the audio options screen.
 *
 * Reads the pad's new-press word (the combined any_edge word when debug_flags &
 * 0x7C03FFFE is non-zero, otherwise the current player's). If byte 0x8011062C
 * is 0 it first builds the screen with audio_options_setup. Button 0x1 or 0x4
 * plays the confirm sound (0x800B5FC4) and sets 0x8011063C to 2 (leave). Button
 * 0x2 on row 2 posts a sound command and starts the chosen song. 0x400 / 0x800
 * move the selected row (0x80110638, 0..3, wrapping) and play the
 * menu_input_sound_updown sound. 0x1000 / 0x2000 change the selected row's
 * setting: row 0 option byte 13 and row 1 option byte 12 (both 0..10,
 * wrapping), row 2 the song number (0x80110640, 0..13, also stored in
 * 0x80110644 and option byte 14, and the song is started), row 3 toggles option
 * byte 15 and posts snd_cmd_music_fade_post. Volume changes go through
 * snd_master_volume_queue. The options array is opt (0x80146108).
 *
 * Every frame it then runs audio_options_anim and, in the modes selected by
 * debug_flags & 0x7C0000, flips byte 0x8011064C and calls audio_options_title_box_set when
 * the player's flag changes. When abort_flag is set or the leave value is
 * non-zero it calls audio_options_exit and either sets gstate_next to 4 / 16 (in
 * the any_edge modes) or calls pause_panel_setup(1).
 *
 * ROM: 0x800D7634 (1804 bytes)
 */
#include "pp_rt.h"

void pp_audio_options_input(void);

void pp_audio_options_input(void)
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
        if (pp_ld_s32(0x801174B4u) & 2080636926)
            {
                var_a1 = 0x80156958u;
                var_a0 = pp_ld_s32(0x8015694Cu);
                spEC = pp_ld_f32(0x80156958u + 0 /*.unk0*/);
                spF0 = pp_ld_f32(0x8015695Cu);
            }
        else
            {
                var_a1 = 0x80156958u + 0 /*.unk0*/;
                temp_v1 = 0x80156958u + 0 /*.unk0*/ + (u32)(pp_ld_s32(0x8015698Cu) * 8) * 1u;
                var_a0 = pp_ld_s32(0x80156998u + (u32)pp_ld_s32(0x8015698Cu) * 4u);
                spEC = pp_ld_f32(temp_v1 + 0 * 1u);
                spF0 = pp_ld_f32(temp_v1 + 4 * 1u);
            }
        if (pp_ld_s8(0x8011062Cu) == 0)
            {
                spF4 = var_a0;
                pp_call_v(0x800D71D0u, "", "audio_options_setup", 0);   /* ROM: a0 = pad word, a1 = 0x80156958; the callee (and its callee 0x800D6E7C) overwrite both before any read */
            }
        if (var_a0 & 5)
            {
                (s32)pp_call_i(0x800B5FC4u, "i", "menu_input_sound_play", 1, pp_ai((u32)var_a0));
                pp_st_s32(0x8011063Cu, 2);
            }
        else
            if (var_a0 & 2)
                {
                    if (pp_ld_s32(0x80110638u) != 0 && pp_ld_s32(0x80110638u) != 1 && pp_ld_s32(0x80110638u) == 2)
                        {
                            (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                            temp_v0 = (s32)pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                            spD4 = temp_v0;
                            pp_st_s8((u32)temp_v0 + 2 * 1u, 1);
                            (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                            (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai((u32)spD4), pp_ai(0));
                            pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)(s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) / 1.0e1f), pp_af(pp_ld_f32(0x801241D4u)), pp_ai(1), pp_ai(0));
                            if (pp_ld_s32(0x80110640u) < 12)
                                {
                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)pp_ld_s32(0x80110640u)), pp_ai(1));
                                }
                            else
                                if (pp_ld_s32(0x80110640u) == 12)
                                    {
                                        if (pp_ld_s32(0x801174B4u) & 2080636926)
                                            {
                                                pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai(6), pp_ai(1));
                                            }
                                        else
                                            {
                                                pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai(0));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                            }
                                    }
                        }
                }
            else
                if (var_a0 & 3072)
                    {
                        var_a2 = 1;
                        if (var_a0 & 1024)
                            {
                                var_a2 = -1;
                            }
                        spE8 = var_a2;
                        (s32)pp_call_i(0x800B5F4Cu, "i", "menu_input_sound_updown", 1, pp_ai((u32)var_a0));
                        var_v1 = pp_ld_s32(0x80110638u);
                        do
                            {
                                temp_t8 = var_v1 + var_a2;
                                pp_st_s32(0x80110638u, temp_t8);
                                var_v1 = temp_t8;
                                if (temp_t8 >= 4)
                                    {
                                        pp_st_s32(0x80110638u, 0);
                                        var_v1 = 0;
                                    }
                                else
                                    if (var_v1 < 0)
                                        {
                                            pp_st_s32(0x80110638u, 3);
                                            var_v1 = 3;
                                        }
                            }
                        while (1 == 0);
                        if (var_v1 == 1 || var_v1 == 2)
                            {
                                pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)(s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) / 1.0e1f), pp_af(pp_ld_f32(0x801241D8u)), pp_ai(1), pp_ai(0));
                                if (pp_ld_s32(0x80110640u) < 12)
                                    {
                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)pp_ld_s32(0x80110640u)), pp_ai(1));
                                    }
                                else
                                    if (pp_ld_s32(0x80110640u) == 12)
                                        {
                                            if (pp_ld_s32(0x801174B4u) & 2080636926)
                                                {
                                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai(6), pp_ai(1));
                                                }
                                            else
                                                {
                                                    pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai(0));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                                }
                                        }
                            }
                    }
                else
                    if (var_a0 & 12288)
                        {
                            var_a3 = 1;
                            if (var_a0 & 4096)
                                {
                                    var_a3 = -1;
                                }
                            spE4 = var_a3;
                            (s32)pp_call_i(0x800B5F88u, "i", "menu_input_sound_leftright", 1, pp_ai((u32)var_a0));
                            switch (pp_ld_s32(0x80110638u))
                                {
                                    case 0:
                                        pp_st_u8(0x80146108u + 13u, (u8)((s8)pp_ld_u8(0x80146108u + 13u) + var_a3));
                                    if ((s8)pp_ld_u8(0x80146108u + 13u) >= 11)
                                        {
                                            pp_st_u8(0x80146108u + 13u, 0);
                                        }
                                    else
                                        if ((s8)pp_ld_u8(0x80146108u + 13u) < 0)
                                            {
                                                pp_st_u8(0x80146108u + 13u, 10);
                                            }
                                    pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)(s8)pp_ld_u8(0x80146108u + 13u) / 1.0e1f), pp_af(pp_ld_f32(0x801241DCu)), pp_ai(0), pp_ai(1));
                                    break;
                                    case 1:
                                        pp_st_u8(0x80146108u + 12 /*.unk0C*/, (u8)((s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) + var_a3));
                                    if ((s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) >= 11)
                                        {
                                            pp_st_u8(0x80146108u + 12 /*.unk0C*/, 0);
                                        }
                                    else
                                        if ((s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) < 0)
                                            {
                                                pp_st_u8(0x80146108u + 12 /*.unk0C*/, 10);
                                            }
                                    pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)(s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) / 1.0e1f), pp_af(pp_ld_f32(0x801241E0u)), pp_ai(1), pp_ai(0));
                                    break;
                                    case 2:
                                        spE4 = var_a3;
                                    (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                                    temp_v0_2 = (s32)pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                                    sp74 = temp_v0_2;
                                    pp_st_s8((u32)temp_v0_2 + 2 * 1u, 1);
                                    spE4 = var_a3;
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                                    (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai((u32)sp74), pp_ai(0));
                                    var_a0_2 = pp_ld_s32(0x80110640u) + var_a3;
                                    pp_st_s32(0x80110640u, var_a0_2);
                                    if (var_a0_2 >= 14)
                                        {
                                            pp_st_s32(0x80110640u, 0);
                                            var_a0_2 = 0;
                                        }
                                    else
                                        if (var_a0_2 < 0)
                                            {
                                                var_a0_2 = 13;
                                                pp_st_s32(0x80110640u, 13);
                                            }
                                    pp_st_s32(0x80110644u, var_a0_2);
                                    pp_st_u8(0x80146108u + 14 /*.unk0E*/, (u8)var_a0_2);
                                    pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af((f32)(s8)pp_ld_u8(0x80146108u + 12 /*.unk0C*/) / 1.0e1f), pp_af(pp_ld_f32(0x801241E4u)), pp_ai(1), pp_ai(0));
                                    if (pp_ld_s32(0x80110640u) < 12)
                                        {
                                            pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)pp_ld_s32(0x80110640u)), pp_ai(1));
                                        }
                                    else
                                        if (pp_ld_s32(0x80110640u) == 12)
                                            {
                                                if (pp_ld_s32(0x801174B4u) & 2080636926)
                                                    {
                                                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai(6), pp_ai(1));
                                                    }
                                                else
                                                    {
                                                        pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai(0));   /* ROM: t0 = 0 (IPA), a0 = 6 unused */
                                                    }
                                            }
                                    break;
                                    case 3:
                                        pp_st_s8(0x80146108u + 15u, (s8)(pp_ld_s8(0x80146108u + 15u) == 0));
                                    pp_call_v(0x800D6E00u, "i", "snd_cmd_music_fade_post", 1, pp_ai((u32)(s32)pp_ld_s8(0x80146108u + 15u)));   /* ROM: a1 = 3, overwritten by the callee before any read */
                                    break;
                                }
                        }
        (s32)pp_call_i(0x800D6914u, "", "audio_options_anim", 0);
        if (pp_ld_s32(0x801174B4u) & 8126464)
            {
                temp_v1_2 = (u32)(pp_ld_s32(0x8015698Cu) * 16) * 1u + 0x80156CF0u;
                if ((pp_ld_s8(temp_v1_2) == 0) != pp_ld_s8(0x8011064Cu))
                    {
                        pp_st_s8(0x8011064Cu, (s8)(pp_ld_s8(temp_v1_2) == 0));
                        (s32)pp_call_i(0x800D67C0u, "", "audio_options_title_box_set", 0);
                    }
            }
        if ((s8)pp_ld_u8(0x80157244u) != 0)
            {
                (s32)pp_call_i(0x800D6698u, "", "audio_options_exit", 0);
                if (pp_ld_s32(0x801174B4u) & 2080636926)
                    {
                        pp_st_s32(0x801174B8u, 4);
                        return;
                    }
                (s32)pp_call_i(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai(1));
                return;
            }
        if (pp_ld_s32(0x8011063Cu) != 0)
            {
                (s32)pp_call_i(0x800D6698u, "", "audio_options_exit", 0);
                if (pp_ld_s32(0x801174B4u) & 2080636926)
                    {
                        pp_st_s32(0x801174B8u, 16);
                        return;
                    }
                (s32)pp_call_i(0x800B4FB0u, "i", "pause_panel_setup", 1, pp_ai(1));
            }
    }
}

PPRet pp_thunk_audio_options_input(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_input();
    return r;
}
const PPPortInfo pp_info_audio_options_input = { "audio_options_input", 0x800D7634u, "", 'v', 32, pp_thunk_audio_options_input, 'g' };
