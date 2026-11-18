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
#include "state.h"
#include "rom_calls.h"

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
        if (LD(video_options.rows_built) == 0)
            return;
        y = 1.0e2f;
        for (i = 0; i < 4; i++)
            {
                if (i == LD(video_options.selected_row))
                    {
                        sel_y = y;
                        if (LD(arr_8011A994, i, ang) < 3.1415927f)
                            ST(arr_8011A994, i, ang, LD(arr_8011A994, i, ang) + 12.566371f * LD(tick_dt));
                        if (3.1415927f < LD(arr_8011A994, i, ang) || LD(video_options.snap_rows) == 1)
                            ST(arr_8011A994, i, ang, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < LD(arr_8011A994, i, ang))
                            ST(arr_8011A994, i, ang, LD(arr_8011A994, i, ang) - 12.566371f * LD(tick_dt));
                        if (LD(arr_8011A994, i, ang) < 0.0f || LD(video_options.snap_rows) == 1)
                            ST(arr_8011A994, i, ang, 0.0f);
                    }
                rom_memcpy(0x8011A994u + (u32)i * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
                rom_memcpy(_fp + 16, 0x8011A994u + (u32)i * 64u + 48 /*.pos*/, 12);
                pp_st_f32(0x8011A994u + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                ST(arr_8011A994, i, pos[1], y);
                ST(arr_8011A994, i, pos[2], 3.0e2f);
                if (LD(video_options.snap_rows) == 0)
                    {
                        if (pp_ld_f32(_fp + 16 + 1 * 4u) + 1.8e2f * LD(tick_dt) < LD(arr_8011A994, i, pos[1]))
                            ST(arr_8011A994, i, pos[1], pp_ld_f32(_fp + 16 + 1 * 4u) + 1.8e2f * LD(tick_dt));
                        if (LD(arr_8011A994, i, pos[1]) < pp_ld_f32(_fp + 16 + 1 * 4u) - 1.8e2f * LD(tick_dt))
                            ST(arr_8011A994, i, pos[1], pp_ld_f32(_fp + 16 + 1 * 4u) - 1.8e2f * LD(tick_dt));
                    }
                ST(arr_8011A994, i + 4, ang, LD(arr_8011A994, i, ang));
                pp_st_f32(0x8011A994u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                ST(arr_8011A994, i + 4, pos[1], LD(arr_8011A994, i, pos[1]));
                ST(arr_8011A994, i + 4, pos[2], LD(arr_8011A994, i, pos[2]));
                mat3_tilt_x(pp_ld_f32(0x8011A994u + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f, 0x8011A994u + (u32)i * 64u + 12 /*.mat*/);
                rom_memcpy(0x8011A994u + (u32)(i + 4) * 64u + 12 /*.mat*/, 0x8011A994u + (u32)i * 64u + 12 /*.mat*/, 36);
                if (1.5707964f < LD(arr_8011A994, i, ang))
                    name = MBOX_FindTexture_Err(0x801226A8u, _fp + 28, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                else
                    name = MBOX_FindTexture_Err(0x801226B8u, _fp + 28, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                scene_node_tex_set((s16)pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/), name, -1);
                scene_node_tex_set((s16)pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/), name, -1);
                if ((vis = pp_ld_s8(0x8011AD40u + (u32)i * 1u)) == 0)
                    {
                        scene_node_hide(pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/), 1, 15);
                        scene_node_hide(pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/), 1, 15);
                    }
                else
                    {
                        scene_node_show(pp_ld_s32(0x8011A994u + (u32)i * 64u + 4 /*.handle*/), 0, 15);
                        if (i < 3)
                            scene_node_show(pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/), 0, 15);
                        else
                            scene_node_hide(pp_ld_s32(0x8011A994u + (u32)(i + 4) * 64u + 4 /*.handle*/), 1, 15);
                        y = y - 4.0e1f;
                    }
            }
        rom_memcpy(_fp + 16, 0x8011A994u + 8 * 64u + 48 /*.pos*/, 12);
        ST(video_options.selector.angle, LD(video_options.selector.angle) + 6.2831855f * LD(tick_dt));
        if (6.2831855f < LD(video_options.selector.angle))
            ST(video_options.selector.angle, LD(video_options.selector.angle) - 6.2831855f);
        rom_memcpy(0x8011A994u + 8 * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
        ST(video_options.selector.x, -1.6e2f);
        ST(video_options.selector.z, 225.0f);
        ST(video_options.selector.y, (sel_y * 225.0f) / 3.0e2f);
        if (LD(video_options.snap_rows) == 0)
            {
                y = LD(video_options.selector.y);
                if (LD(video_options.selector_step) < (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        ST(video_options.selector_step, (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f);
                        ST(video_options.selector_step, LD(video_options.selector_step) < 5.4e2f * LD(video_options.speed_scale) ? LD(video_options.selector_step) : 5.4e2f * LD(video_options.speed_scale));
                        ST(video_options.selector_step, 1.8e2f * LD(video_options.speed_scale) < LD(video_options.selector_step) ? LD(video_options.selector_step) : 1.8e2f * LD(video_options.speed_scale));
                    }
                if (pp_ld_f32(_fp + 16 + 1 * 4u) + LD(video_options.selector_step) * LD(tick_dt) < y)
                    ST(video_options.selector.y, pp_ld_f32(_fp + 16 + 1 * 4u) + LD(video_options.selector_step) * LD(tick_dt));
                else
                    if (y < pp_ld_f32(_fp + 16 + 1 * 4u) - LD(video_options.selector_step) * LD(tick_dt))
                        ST(video_options.selector.y, pp_ld_f32(_fp + 16 + 1 * 4u) - LD(video_options.selector_step) * LD(tick_dt));
                    else
                        ST(video_options.selector_step, 1.8e2f * LD(video_options.speed_scale));
            }
        mat3_turn_z(pp_ld_f32(0x8011A994u + 8 * 64u + 8 /*.ang*/), 0x8011A994u + 8 * 64u + 12 /*.mat*/);
        mat3_tilt_x(1.5707964f, 0x8011A994u + 8 * 64u + 12 /*.mat*/);
        mat3_scale(0x8011A994u + 8 * 64u + 12 /*.mat*/, 0x8011A994u + 8 * 64u + 12 /*.mat*/, 0.4f);
        ST(video_options.snap_rows, 0);
    }
}

PPRet pp_thunk_video_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_video_options_draw();
    return r;
}
const PPPortInfo pp_info_video_options_draw = { "video_options_draw", 0x800B59F0u, "", 'v', 32, pp_thunk_video_options_draw, 'g' };
