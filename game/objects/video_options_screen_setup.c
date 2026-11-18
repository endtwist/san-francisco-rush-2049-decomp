/*
 * video_options_screen_setup — builds the HUD name panel and its scene nodes.
 *
 * Sets 0x80117428 and runs video_options_names_layout for the layout. If any bit of
 * 0x7BFFFFFE is set in the HUD flags 0x801174B4 it calls view_frame_quads_create,
 * creates scene nodes for the 12 records (64 bytes at 0x8011A994) that have
 * none, sets textures and tilted matrices on three of them, calls
 * view_records_reset_all and creates a multi-blit from the list at 0x8011ACA0;
 * otherwise it creates the multi-blit from 0x8011ACE8. It then copies two
 * bytes into 0x8011AD4C and 0x8011AD50, runs 0x800B6138, advances the index
 * 0x8011AD44 to the next nonzero entry of 0x8011AD40[4] and clears the panel
 * state bytes.
 *
 * ROM: 0x800B8820 (1012 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_video_options_screen_setup(void);

/* video_options_screen_setup @ 0x800B8820 */
void pp_video_options_screen_setup(void)
{
    PP_FRAME(_fp, 24);
    {
        u32 rec;
        u32 keep;
        s32 id;
        s32 flags;
        s32 v1;
        u32 s;
        f32 ang;
        s32 idx;
        pp_st_u8(0x80117428u, 1);
        video_options_names_layout();
        if (LD(g_gstate) & 2080636926)
            {
                pp_call_v(0x800B8374u, "i", "view_frame_quads_create", 1, pp_ai(0));
                keep = pp_ld_u32(0x8011AD88u);
                for (rec = 0x8011A994u; rec != 0x8011A994u + 768 * 1u; rec += 64 * 1u)
                    {
                        if (pp_ld_s32(rec + 4 * 1u) == -1)
                            {
                                rom_memcpy(rec + 12 * 1u, 0x8011418Cu, 36);
                                s = res_record_find_by_name(pp_ld_u32(0x8011A970u + (u32)pp_ld_s32(rec) * 4u), 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                                v1 = pp_ld_s32(rec);
                                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                                id = scene_node_create(s, rec + 12 * 1u, -1, flags);
                                pp_st_s32(rec + 4 * 1u, id);
                                pp_st_u32(0x8012E700u + (u32)(id * 68) * 1u + 60 * 1u, keep);
                            }
                    }
                scene_node_tex_set((s32)pp_ld_s16(0x8011AB9Au), MBOX_FindTexture_Err(0x8012268Cu, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                scene_node_tex_set((s32)pp_ld_s16(0x8011ABDAu), MBOX_FindTexture_Err(0x80122694u, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                rom_memcpy(0x8011ABE0u, 0x8011418Cu, 36);
                ang = pp_ld_f32(0x80123DE4u);
                mat3_tilt_x(ang, 0x8011ABE0u);
                pp_st_f32(0x8011AC08u, pp_ld_f32(0x80123DE8u));
                pp_st_f32(0x8011AC0Cu, 1.0e2f);
                pp_st_f32(0x8011AC04u, pp_ld_f32(0x80123DECu));
                mat3_scale(0x8011ABE0u, 0x8011ABE0u, 0.5f);
                rom_memcpy(0x8011AC20u, 0x8011418Cu, 36);
                mat3_tilt_x(ang, 0x8011AC20u);
                pp_st_f32(0x8011AC48u, pp_ld_f32(0x80123DE8u));
                pp_st_f32(0x8011AC4Cu, 1.0e2f);
                pp_st_f32(0x8011AC44u, pp_ld_f32(0x80123DF0u));
                scene_node_tex_set((s32)pp_ld_s16(0x8011AC5Au), MBOX_FindTexture_Err(0x80122698u, _fp + 0, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1), -1);
                rom_memcpy(0x8011AC60u, 0x8011418Cu, 36);
                mat3_tilt_x(ang, 0x8011AC60u);
                pp_st_f32(0x8011AC88u, 115.0f);
                pp_st_f32(0x8011AC84u, 0.0f);
                pp_st_f32(0x8011AC8Cu, 2.0e2f);
                ST(video_options.rows_built, 1);
                ST(video_options.snap_rows, 1);
                view_records_reset_all();
                pp_st_s32(0x8011AD34u, NewMultiBlit(0, 0, 0x8011ACA0u, 2));
            }
        else
            {
                pp_st_s32(0x8011AD34u, NewMultiBlit(0, 0, 0x8011ACE8u, 2));
            }
        ST(video_options.y_offset, LD(g_options.screen_y_offset));
        ST(video_options.x_offset, LD(g_options.screen_x_offset));
        controller_and_player_input_clear();
        idx = LD(video_options.selected_row);
        if (pp_ld_s8(0x8011AD40u + (u32)idx * 1u) == 0)
            {
                for (; ; )
                    {
                        idx++;
                        ST(video_options.selected_row, idx);
                        if (idx >= 4)
                            {
                                ST(video_options.selected_row, 0);
                                break;
                            }
                        if (pp_ld_s8(0x8011AD40u + (u32)idx * 1u) != 0)
                            {
                                break;
                            }
                    }
            }
        pp_st_u8(0x8011AD54u, 0);
        pp_st_u8(0x8011AD58u, 0);
        pp_st_u8(0x8011AD5Cu, 0);
        ST(video_options.leave_code, 0);
        pp_st_u8(0x8011AD30u, 1);
    }
}

PPRet pp_thunk_video_options_screen_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_screen_setup();
    return r;
}
const PPPortInfo pp_info_video_options_screen_setup = { "video_options_screen_setup", 0x800B8820u, "", 'v', 32, pp_thunk_video_options_screen_setup, 'g' };
