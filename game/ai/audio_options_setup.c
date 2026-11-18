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
#include "state.h"
#include "rom_calls.h"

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
        audio_options_layout_measure();
        if (LD(g_gstate) & 2080636926)
            {
                pp_call_v(0x800B8374u, "i", "view_frame_quads_create", 1, pp_ai(0));
                keep = pp_ld_u32(0x80110660u);
                for (rec = 0x801102B4u; rec != 0x801102B4u + 768 * 1u; rec += 64 * 1u)
                    {
                        if (pp_ld_s32(rec + 4 * 1u) == -1)
                            {
                                rom_memcpy(rec + 12 * 1u, 0x8011418Cu, 36);
                                s = res_record_find_by_name(pp_ld_u32(0x80110290u + (u32)pp_ld_s32(rec) * 4u), 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                                v1 = pp_ld_s32(rec);
                                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                                id = scene_node_create(s, rec + 12 * 1u, -1, flags);
                                pp_st_s32(rec + 4 * 1u, id);
                                pp_st_u32(0x8012E700u + (u32)(id * 68) * 1u + 60 * 1u, keep);
                            }
                    }
                scene_node_tex_set((s32)pp_ld_s16(0x801104BAu), MBOX_FindTexture_Err(0x8011F6F0u, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                scene_node_tex_set((s32)pp_ld_s16(0x801104FAu), MBOX_FindTexture_Err(0x8011F6F8u, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                rom_memcpy(0x80110500u, 0x8011418Cu, 36);
                ang = pp_ld_f32(0x801241C0u);
                mat3_tilt_x(ang, 0x80110500u);
                pp_st_f32(0x80110528u, pp_ld_f32(0x801241C4u));
                pp_st_f32(0x8011052Cu, 1.0e2f);
                pp_st_f32(0x80110524u, pp_ld_f32(0x801241C8u));
                mat3_scale(0x80110500u, 0x80110500u, 0.5f);
                rom_memcpy(0x80110540u, 0x8011418Cu, 36);
                mat3_tilt_x(ang, 0x80110540u);
                pp_st_f32(0x80110568u, pp_ld_f32(0x801241C4u));
                pp_st_f32(0x8011056Cu, 1.0e2f);
                pp_st_f32(0x80110564u, pp_ld_f32(0x801241CCu));
                scene_node_tex_set((s32)pp_ld_s16(0x8011057Au), MBOX_FindTexture_Err(0x8011F6FCu, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                rom_memcpy(0x80110580u, 0x8011418Cu, 36);
                mat3_tilt_x(ang, 0x80110580u);
                pp_st_f32(0x801105A8u, 115.0f);
                pp_st_f32(0x801105A4u, 0.0f);
                pp_st_f32(0x801105ACu, 2.0e2f);
                ST(audio_options.rows_built, 1);
                ST(audio_options.snap, 1);
                view_records_reset_all();
                pp_st_s32(0x80110630u, NewMultiBlit(0, 0, 0x801105C0u, 1));
            }
        else
            {
                pp_st_s32(0x80110630u, NewMultiBlit(0, 0, 0x801105E4u, 2));
            }
        controller_and_player_input_clear();
        ST(audio_options.leave_state, 0);
        ST(audio_options.song, LD(g_options.song));
        if (LD(audio_options.selected_row) == 1 || LD(audio_options.selected_row) == 2)
            {
                rom_osRecvMesg(0x80142728u, 0, 1);
                msg = snd_cmd_alloc();
                pp_st_u8(msg + 2 * 1u, 1);
                rom_osSendMesg(0x80142728u, 0, 0);
                rom_osSendMesg(0x801427A8u, msg, 0);
                blend = (f32)LD(g_options.music_volume) / 1.0e1f;
                snd_master_volume_queue(blend, pp_ld_f32(0x801241D0u), 1, 0);
                n = LD(audio_options.song);
                if (n < 12)
                    {
                        sync_entry_register(n, 1);
                    }
                else
                    if (n == 12)
                        {
                            if (LD(g_gstate) & 2080636926)
                                {
                                    sync_entry_register(6, 1);
                                }
                            else
                                {
                                    music_start_selected(0);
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
