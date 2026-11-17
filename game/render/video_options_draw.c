/*
 * video_options_draw — draws the VIDEO options screen.
 *
 * Draws the VIDEO options screen: four rows of button models, each with a left
 * and a right copy, and a spinning cursor model. Does nothing unless 0x8011AC94
 * is non-zero. The row selected in 0x8011AD44 turns up to an angle of pi and the
 * others back to 0; the rows are stacked from y = 100 downward in steps of 40
 * (hidden rows, flagged in the bytes at 0x8011AD40, take no space). A button
 * shows the BUTTON_SELECT texture once its angle is past pi/2 and BUTTON before
 * that, and its position eases toward the stacked place. The cursor, at the
 * selected row's height, spins at 2*pi per second and is scaled by 0.4.
 * Row scene nodes are shown or hidden with scene_node_show / scene_node_hide.
 * The speed constants come from 0x8002EB94, the frame time.
 *
 * ROM: 0x800B59F0 (1372 bytes)
 */
#include "pp_rt.h"

void pp_video_options_draw(void);

/* The string "BUTTON" is read from 0x801226B8 (the image holds four copies). */

/* The string "BUTTON_SELECT" is read from 0x801226A8 (the image holds four copies). */

void pp_video_options_draw(void)
{
    PP_FRAME(_fp, 32);
    {
        f32 d;
        f32 sel_y;
        s32 vis;
        s32 i;
        s32 name;
        f32 y;
        if (pp_ld_s32(0x8011AC94u) == 0)
            return;
        y = 1.0e2f;
        for (i = 0; i < 4; i++)
            {
                if (i == pp_ld_s32(0x8011AD44u))
                    {
                        sel_y = y;
                        if (pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) < 3.1415927f)
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) + 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (3.1415927f < pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) || pp_ld_s32(0x8011AC98u) == 1)
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/))
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) - 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) < 0.0f || pp_ld_s32(0x8011AC98u) == 1)
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/, 0.0f);
                    }
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011A994u + (u32)i * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 16), pp_ai(0x8011A994u + (u32)i * 64u + 48 /*.pos*/), pp_ai(12));
                pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, y);
                pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 2 * 4u, 3.0e2f);
                if (pp_ld_s32(0x8011AC98u) == 0)
                    {
                        if (pp_ld_f32(_fp + 16 + 1 * 4u) + 1.8e2f * pp_ld_f32(0x8002EB94u) < pp_ld_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u))
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + 1.8e2f * pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) < pp_ld_f32(_fp + 16 + 1 * 4u) - 1.8e2f * pp_ld_f32(0x8002EB94u))
                            pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) - 1.8e2f * pp_ld_f32(0x8002EB94u));
                    }
                pp_st_f32(0x8011A994u + (u32)(i + 4) * 64u + 8 /*.ang*/, pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/));
                pp_st_f32(0x8011A994u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                pp_st_f32(0x8011A994u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u));
                pp_st_f32(0x8011A994u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 2 * 4u, pp_ld_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 2 * 4u));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f), pp_ai(0x8011A994u + (u32)i * 64u + 12 /*.mat*/));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011A994u + (u32)(i + 4) * 64u + 12 /*.mat*/), pp_ai(0x8011A994u + (u32)i * 64u + 12 /*.mat*/), pp_ai(36));
                if (1.5707964f < pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/))
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x801226A8u), pp_ai(_fp + 28), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                else
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x801226B8u), pp_ai(_fp + 28), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                if ((vis = pp_ld_s8(0x8011AD40u + (u32)i * 1u)) == 0)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/)), pp_ai(1), pp_ai(15));
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai(1), pp_ai(15));
                    }
                else
                    {
                        pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                        if (i < 3)
                            pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                        else
                            pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai(1), pp_ai(15));
                        y = y - 4.0e1f;
                    }
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 16), pp_ai(0x8011A994u + 8 * 64u + 48 /*.pos*/), pp_ai(12));
        pp_st_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/) + 6.2831855f * pp_ld_f32(0x8002EB94u));
        if (6.2831855f < pp_ld_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/))
            pp_st_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/) - 6.2831855f);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011A994u + 8 * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
        pp_st_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 0 * 4u, -1.6e2f);
        pp_st_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 2 * 4u, 225.0f);
        pp_st_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, (sel_y * 225.0f) / 3.0e2f);
        if (pp_ld_s32(0x8011AC98u) == 0)
            {
                y = pp_ld_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 1 * 4u);
                if (pp_ld_f32(0x80152678u) < (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        pp_st_f32(0x80152678u, (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f);
                        pp_st_f32(0x80152678u, pp_ld_f32(0x80152678u) < 5.4e2f * pp_ld_f32(0x8011AC9Cu) ? pp_ld_f32(0x80152678u) : 5.4e2f * pp_ld_f32(0x8011AC9Cu));
                        pp_st_f32(0x80152678u, 1.8e2f * pp_ld_f32(0x8011AC9Cu) < pp_ld_f32(0x80152678u) ? pp_ld_f32(0x80152678u) : 1.8e2f * pp_ld_f32(0x8011AC9Cu));
                    }
                if (pp_ld_f32(_fp + 16 + 1 * 4u) + pp_ld_f32(0x80152678u) * pp_ld_f32(0x8002EB94u) < y)
                    pp_st_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + pp_ld_f32(0x80152678u) * pp_ld_f32(0x8002EB94u));
                else
                    if (y < pp_ld_f32(_fp + 16 + 1 * 4u) - pp_ld_f32(0x80152678u) * pp_ld_f32(0x8002EB94u))
                        pp_st_f32(0x8011A994u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) - pp_ld_f32(0x80152678u) * pp_ld_f32(0x8002EB94u));
                    else
                        pp_st_f32(0x80152678u, 1.8e2f * pp_ld_f32(0x8011AC9Cu));
            }
        pp_call_v(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/)), pp_ai(0x8011A994u + 8 * 64u + 12 /*.mat*/));
        pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(1.5707964f), pp_ai(0x8011A994u + 8 * 64u + 12 /*.mat*/));
        pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(0x8011A994u + 8 * 64u + 12 /*.mat*/), pp_ai(0x8011A994u + 8 * 64u + 12 /*.mat*/), pp_af(0.4f));
        pp_st_s32(0x8011AC98u, 0);
    }
}

PPRet pp_thunk_video_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_draw();
    return r;
}
const PPPortInfo pp_info_video_options_draw = { "video_options_draw", 0x800B59F0u, "", 'v', 32, pp_thunk_video_options_draw, 'g' };
