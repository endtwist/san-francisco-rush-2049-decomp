/*
 * options_menu_anim — animates the options screen's 3D rows.
 *
 * Per frame it moves, scales and turns the scene nodes of the options rows (mat3_tilt_x, mat3_turn_z, mat3_scale; slide angles at 0x8011650C), shows or hides them (scene_node_show, scene_node_hide), and switches the
 * texture of the BUTTON and BUTTON_SELECT nodes for the selected row (0x80116D9C).
 *
 * ROM: 0x800DA2C0 (2316 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_options_menu_anim(void);

/* NOTE: string "BUTTON": 4 copies in the image; the retail code of options_menu_anim addresses 0x80121058 */

/* NOTE: string "BUTTON_SELECT": 4 copies in the image; the retail code of options_menu_anim addresses 0x80121048 */

void pp_options_menu_anim(void)
{
    PP_FRAME(_fp, 48);
    {
        f32 gap;
        s8 flag;
        s32 i;
        s32 j;
        s32 n;
        s32 name;
        s32 yi;
        f32 y;
        f32 sel_y;
        f32 speed;
        flag = 1;
        pp_copy(_fp + 44, 0x80116DB0u, 4u);
        if (LD(options_menu.list_mode) == 0)
            return;
        n = 0;
        for (j = 0; j < LD(cursor_116D9C); j++)
            {
                if (pp_ld_s32(0x80116D14u + (u32)j * 4u) != 0)
                    n++;
            }
        rom_memcpy(_fp + 16, 0x8011650Cu + 28 * 64u + 48 /*.pos*/, 12);
        pp_st_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/) + 6.2831855f * LD(tick_dt));
        if (6.2831855f < pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/))
            pp_st_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/) - 6.2831855f);
        rom_memcpy(0x8011650Cu + 28 * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 0 * 4u, -1.6e2f);
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 2 * 4u, 225.0f);
        sel_y = 75.0f - ((f32)n * 165.0f) / (f32)(LD(options_menu.row_count) - 1);
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, sel_y);
        if (LD(options_menu.snap) == 0)
            {
                y = pp_ld_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u);
                speed = LD(options_menu.row_speed);
                if (speed < (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        speed = (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f;
                        if (!(speed < 5.4e2f))
                            speed = 5.4e2f;
                        if (!(1.8e2f < speed))
                            speed = 1.8e2f;
                    }
                if (pp_ld_f32(_fp + 16 + 1 * 4u) + speed * LD(tick_dt) < y)
                    {
                        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + speed * LD(tick_dt));
                        ST(options_menu.row_speed, speed);
                    }
                else
                    if (y < pp_ld_f32(_fp + 16 + 1 * 4u) - speed * LD(tick_dt))
                        {
                            pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) - speed * LD(tick_dt));
                            ST(options_menu.row_speed, speed);
                        }
                    else
                        {
                            ST(options_menu.row_speed, 1.8e2f);
                        }
            }
        mat3_turn_z(pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/), 0x8011650Cu + 28 * 64u + 12 /*.mat*/);
        mat3_tilt_x(1.5707964f, 0x8011650Cu + 28 * 64u + 12 /*.mat*/);
        mat3_scale(0x8011650Cu + 28 * 64u + 12 /*.mat*/, 0x8011650Cu + 28 * 64u + 12 /*.mat*/, 0.4f);
        yi = pp_f2i_s32(sel_y * 1.33f + (f32)(n * 40));
        for (i = 0; i < 14; i++)
            {
                if (i == LD(cursor_116D9C))
                    {
                        if (LD(arr_8011650C, i, ang) < 3.1415927f)
                            ST(arr_8011650C, i, ang, LD(arr_8011650C, i, ang) + 12.566371f * LD(tick_dt));
                        if (3.1415927f < LD(arr_8011650C, i, ang))
                            ST(arr_8011650C, i, ang, 3.1415927f);
                        if (LD(options_menu.snap) != 0)
                            ST(arr_8011650C, i, ang, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < LD(arr_8011650C, i, ang))
                            ST(arr_8011650C, i, ang, LD(arr_8011650C, i, ang) - 12.566371f * LD(tick_dt));
                        if (LD(arr_8011650C, i, ang) < 0.0f)
                            ST(arr_8011650C, i, ang, 0.0f);
                        if (LD(options_menu.snap) != 0)
                            ST(arr_8011650C, i, ang, 0.0f);
                    }
                ST(arr_8011650C, i + 14, ang, LD(arr_8011650C, i, ang));
                rom_memcpy(0x8011650Cu + (u32)i * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
                rom_memcpy(0x8011650Cu + (u32)(i + 14) * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
                rom_memcpy(_fp + 16, 0x8011650Cu + (u32)i * 64u + 48 /*.pos*/, 12);
                pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                ST(arr_8011650C, i, pos[1], (f32)yi);
                ST(arr_8011650C, i, pos[2], 3.0e2f);
                if (LD(options_menu.snap) == 0)
                    {
                        speed = pp_ld_f32(0x80152740u);
                        if (speed < (fabsf(LD(arr_8011650C, i, pos[1]) - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                            {
                                speed = (fabsf(LD(arr_8011650C, i, pos[1]) - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f;
                                if (!(speed < 5.4e2f))
                                    speed = 5.4e2f;
                            }
                        if (pp_ld_f32(_fp + 16 + 1 * 4u) + speed * LD(tick_dt) < LD(arr_8011650C, i, pos[1]))
                            {
                                flag = 0;
                                ST(arr_8011650C, i, pos[1], pp_ld_f32(_fp + 16 + 1 * 4u) + speed * LD(tick_dt));
                            }
                        else
                            if (LD(arr_8011650C, i, pos[1]) < pp_ld_f32(_fp + 16 + 1 * 4u) - speed * LD(tick_dt))
                                {
                                    flag = 0;
                                    ST(arr_8011650C, i, pos[1], pp_ld_f32(_fp + 16 + 1 * 4u) - speed * LD(tick_dt));
                                }
                        pp_st_f32(0x80152740u, speed);
                    }
                pp_st_f32(0x8011650Cu + (u32)(i + 14) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                ST(arr_8011650C, i + 14, pos[1], (LD(arr_8011650C, i, pos[1]) * 31.0f) / 3.0e1f);
                ST(arr_8011650C, i + 14, pos[2], 3.1e2f);
                mat3_tilt_x(pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f, 0x8011650Cu + (u32)i * 64u + 12 /*.mat*/);
                mat3_tilt_x(pp_ld_f32(0x8011650Cu + (u32)(i + 14) * 64u + 8 /*.ang*/) - 1.5707964f, 0x8011650Cu + (u32)(i + 14) * 64u + 12 /*.mat*/);
                if (1.5707964f < LD(arr_8011650C, i, ang))
                    name = MBOX_FindTexture_Err(0x80121048u, _fp + 40, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                else
                    name = MBOX_FindTexture_Err(0x80121058u, _fp + 40, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                scene_node_tex_set((s16)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/), name, -1);
                scene_node_tex_set((s16)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/), name, -1);
                if (1.4e2f < LD(arr_8011650C, i, pos[1]) || LD(arr_8011650C, i, pos[1]) < -1.6e2f)
                    ST(arr_8011650C, i, alpha, 0);
                else
                    if (1.0e2f < LD(arr_8011650C, i, pos[1]))
                        ST(arr_8011650C, i, alpha, pp_f2i_u8(255.0f - ((LD(arr_8011650C, i, pos[1]) - 1.0e2f) * 255.0f) / 4.0e1f));
                    else
                        if (LD(arr_8011650C, i, pos[1]) < -1.2e2f)
                            ST(arr_8011650C, i, alpha, pp_f2i_u8(255.0f - ((-1.2e2f - LD(arr_8011650C, i, pos[1])) * 255.0f) / 4.0e1f));
                        else
                            ST(arr_8011650C, i, alpha, 255);
                pp_st_u8(_fp + 44 + 3 /*.a*/, LD(arr_8011650C, i, alpha));
                ST(arr_8011650C, i + 14, alpha, pp_ld_u8(_fp + 44 + 3 /*.a*/));
                pp_copy(0x8012E700u + (u32)(s16)LD(arr_8011650C, i, handle) * 68u + 60 /*.color*/, _fp + 44, 4u);
                pp_copy(0x8012E700u + (u32)(s16)LD(arr_8011650C, i + 14, handle) * 68u + 60 /*.color*/, _fp + 44, 4u);
                if (pp_ld_s32(0x80116D14u + (u32)i * 4u) == 0)
                    {
                        scene_node_hide(pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/), 0, 15);
                        scene_node_hide(pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/), 0, 15);
                        ST(arr_8011650C, i, alpha, 0);
                    }
                else
                    {
                        if (pp_ld_u8(_fp + 44 + 3 /*.a*/) == 0)
                            {
                                scene_node_hide(pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/), 0, 15);
                                scene_node_hide(pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/), 0, 15);
                            }
                        else
                            {
                                scene_node_show(pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/), 0, 15);
                                scene_node_show(pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/), 0, 15);
                            }
                        yi = (s32)((f32)yi - 4.0e1f);
                    }
            }
        if (flag == 1)
            pp_st_f32(0x80152740u, 0.0f);
        ST(options_menu.snap, 0);
    }
}

PPRet pp_thunk_options_menu_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_anim();
    return r;
}
const PPPortInfo pp_info_options_menu_anim = { "options_menu_anim", 0x800DA2C0u, "", 'v', 32, pp_thunk_options_menu_anim, 'g' };
