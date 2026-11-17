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
        pp_call_v(0x800B8650u, "", "video_options_names_layout", 0);
        if (pp_ld_u32(0x801174B4u) & 2080636926)
            {
                pp_call_v(0x800B8374u, "i", "view_frame_quads_create", 1, pp_ai(0));
                keep = pp_ld_u32(0x8011AD88u);
                for (rec = 0x8011A994u; rec != 0x8011A994u + 768 * 1u; rec += 64 * 1u)
                    {
                        if (pp_ld_s32(rec + 4 * 1u) == -1)
                            {
                                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(rec + 12 * 1u), pp_ai(0x8011418Cu), pp_ai(36));
                                s = pp_call_i(0x80092E2Cu, "iiii", "res_record_find_by_name", 4, pp_ai(pp_ld_u32(0x8011A970u + (u32)pp_ld_s32(rec) * 4u)), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                                v1 = pp_ld_s32(rec);
                                flags = v1 == 0 || v1 == 1 || v1 == 2 ? 270336 : 0;
                                id = (s32)pp_call_i(0x8008E26Cu, "iiii", "scene_node_create", 4, pp_ai(s), pp_ai(rec + 12 * 1u), pp_ai((u32)-1), pp_ai((u32)flags));
                                pp_st_s32(rec + 4 * 1u, id);
                                pp_st_u32(0x8012E700u + (u32)(id * 68) * 1u + 60 * 1u, keep);
                            }
                    }
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011AB9Au)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x8012268Cu), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011ABDAu)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x80122694u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011ABE0u), pp_ai(0x8011418Cu), pp_ai(36));
                ang = pp_ld_f32(0x80123DE4u);
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x8011ABE0u));
                pp_st_f32(0x8011AC08u, pp_ld_f32(0x80123DE8u));
                pp_st_f32(0x8011AC0Cu, 1.0e2f);
                pp_st_f32(0x8011AC04u, pp_ld_f32(0x80123DECu));
                pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(0x8011ABE0u), pp_ai(0x8011ABE0u), pp_af(0.5f));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011AC20u), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x8011AC20u));
                pp_st_f32(0x8011AC48u, pp_ld_f32(0x80123DE8u));
                pp_st_f32(0x8011AC4Cu, 1.0e2f);
                pp_st_f32(0x8011AC44u, pp_ld_f32(0x80123DF0u));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s32)pp_ld_s16(0x8011AC5Au)), pp_ai(pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x80122698u), pp_ai(_fp + 0), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1))), pp_ai((u32)-1));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011AC60u), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(ang), pp_ai(0x8011AC60u));
                pp_st_f32(0x8011AC88u, 115.0f);
                pp_st_f32(0x8011AC84u, 0.0f);
                pp_st_f32(0x8011AC8Cu, 2.0e2f);
                pp_st_s32(0x8011AC94u, 1);
                pp_st_s32(0x8011AC98u, 1);
                pp_call_v(0x800B82C8u, "", "view_records_reset_all", 0);
                pp_st_s32(0x8011AD34u, (s32)pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x8011ACA0u), pp_ai(2)));
            }
        else
            {
                pp_st_s32(0x8011AD34u, (s32)pp_call_i(0x800B37E8u, "iiii", "NewMultiBlit", 4, pp_ai(0), pp_ai(0), pp_ai(0x8011ACE8u), pp_ai(2)));
            }
        pp_st_s32(0x8011AD4Cu, pp_ld_s8(0x8014611Cu));
        pp_st_s32(0x8011AD50u, pp_ld_s8(0x8014611Bu));
        pp_call_v(0x800B6138u, "", "controller_and_player_input_clear", 0);
        idx = pp_ld_s32(0x8011AD44u);
        if (pp_ld_s8(0x8011AD40u + (u32)idx * 1u) == 0)
            {
                for (; ; )
                    {
                        idx++;
                        pp_st_s32(0x8011AD44u, idx);
                        if (idx >= 4)
                            {
                                pp_st_s32(0x8011AD44u, 0);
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
        pp_st_s32(0x8011AD3Cu, 0);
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
