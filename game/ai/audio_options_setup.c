/*
 * audio_options_setup — builds the audio options screen and starts its
 * sound.
 *
 * Measures the layout (audio_options_layout_measure). When any of the
 * debug_flags bits in the 0x7C03FFFE mask is set it also creates the
 * scene nodes for the twelve 64-byte records at 0x801102B4 that do not
 * have one yet, sets their textures, prepares three 3x3 matrices (tilted
 * by a constant angle and scaled) with fixed positions, resets the
 * particle state, and builds the multi-blit descriptor 0x80110630; with no
 * flag set it builds a different two-element blit instead. Then it clears
 * the race state, copies the current selection (0x80146116) to 0x80110640
 * and, when 0x80110638 is 1 or 2, sends a sound command, sets the playback
 * speed from option 0x80146114 / 10 and registers the sync entry for the
 * selected value (value 12 registers entry 6 with debug flags, otherwise
 * starts the selected music). Finally sets 0x8011062C = 1.
 *
 * ROM: 0x800D71D0 (1124 bytes)
 */
#include "pp_rt.h"

void pp_audio_options_setup(void);


void pp_audio_options_setup(void)
{
    PP_FRAME(_fp, 24);
    {
        u32 rec;
        u32 keep;
        s32 id;
        s32 flags;
        s32 v1;
        u32 s;
        u32 msg;
        f32 ang;
        f32 blend;
        s32 n;
        pp_st_u8(0x80117428u, 1);
        pp_call_v(0x800D6E7Cu, "", "audio_options_layout_measure", 0);
        if (pp_ld_u32(0x801174B4u) & 2080636926)
            {
                pp_call_v(0x800B8374u, "i", "view_frame_quads_create", 1, pp_ai(0));
                keep = pp_ld_u32(0x80110660u);
                for (rec = 0x801102B4u; rec != 0x801102B4u + 768 * 1u; rec += 64 * 1u)
                    {
                        if (pp_ld_s32(rec + 4 * 1u) == -1)
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(rec + 12 * 1u), pp_ai(0x8011418Cu), pp_ai(36));
                                s = pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(pp_ld_u32(0x80110290u + (u32)pp_ld_s32(rec) * 4u)), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                                v1 = pp_ld_s32(rec);
                                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                                id = (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(s), pp_ai(rec + 12 * 1u), pp_ai((u32)-1), pp_ai((u32)flags));
                                pp_st_s32(rec + 4 * 1u, id);
                                pp_st_u32(0x8012E700u + (u32)(id * 68) * 1u + 60 * 1u, keep);
                            }
                    }
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x801104BAu)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x8011F6F0u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x801104FAu)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x8011F6F8u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80110500u), pp_ai(0x8011418Cu), pp_ai(36));
                ang = pp_ld_f32(0x801241C0u);
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x80110500u));
                pp_st_f32(0x80110528u, pp_ld_f32(0x801241C4u));
                pp_st_f32(0x8011052Cu, 1.0e2f);
                pp_st_f32(0x80110524u, pp_ld_f32(0x801241C8u));
                pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(0x80110500u), pp_ai(0x80110500u), pp_af(0.5f));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80110540u), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x80110540u));
                pp_st_f32(0x80110568u, pp_ld_f32(0x801241C4u));
                pp_st_f32(0x8011056Cu, 1.0e2f);
                pp_st_f32(0x80110564u, pp_ld_f32(0x801241CCu));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011057Au)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x8011F6FCu), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x80110580u), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x80110580u));
                pp_st_f32(0x801105A8u, 115.0f);
                pp_st_f32(0x801105A4u, 0.0f);
                pp_st_f32(0x801105ACu, 2.0e2f);
                pp_st_s32(0x801105B4u, 1);
                pp_st_s32(0x801105B8u, 1);
                pp_call_v(0x800B82C8u, "", "view_records_reset_all", 0);
                pp_st_s32(0x80110630u, (s32)pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x801105C0u), pp_ai(1)));
            }
        else
            {
                pp_st_s32(0x80110630u, (s32)pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x801105E4u), pp_ai(2)));
            }
        pp_call_v(0x800B6138u, "", "controller_and_player_input_clear", 0);
        pp_st_s32(0x8011063Cu, 0);
        pp_st_s32(0x80110640u, pp_ld_s8(0x80146116u));
        if (pp_ld_s32(0x80110638u) == 1 || pp_ld_s32(0x80110638u) == 2)
            {
                (s32)pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
                msg = pp_call_i(0x80091B00u, "", "snd_cmd_alloc", 0);
                pp_st_u8(msg + 2 * 1u, 1);
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
                (s32)pp_call_i(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x801427A8u), pp_ai(msg), pp_ai(0));
                blend = (f32)pp_ld_s8(0x80146114u) / 1.0e1f;
                pp_call_v(0x800C9210u, "ffii", "snd_master_volume_queue", 4, pp_af(blend), pp_af(pp_ld_f32(0x801241D0u)), pp_ai(1), pp_ai(0));
                n = pp_ld_s32(0x80110640u);
                if (n < 12)
                    {
                        pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai((u32)n), pp_ai(1));
                    }
                else
                    if (n == 12)
                        {
                            if (pp_ld_u32(0x801174B4u) & 2080636926)
                                {
                                    pp_call_v(0x800C9194u, "ii", "sync_entry_register", 2, pp_ai(6), pp_ai(1));
                                }
                            else
                                {
                                    pp_call_v(0x800D6160u, "i", "music_start_selected", 1, pp_ai(0));
                                }
                        }
            }
        pp_st_u8(0x8011062Cu, 1);
    }
}

PPRet pp_thunk_audio_options_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_setup();
    return r;
}
const PPPortInfo pp_info_audio_options_setup = { "audio_options_setup", 0x800D71D0u, "", 'v', 32, pp_thunk_audio_options_setup, 'g' };
