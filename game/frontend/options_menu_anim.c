/*
 * options_menu_anim — animates the options screen's 3D rows.
 *
 * Per frame it moves, scales and turns the scene nodes of the options rows (mat3_tilt_x, mat3_turn_z, mat3_scale; slide angles at 0x8011650C), shows or hides them (scene_node_show, scene_node_hide), and switches the
 * texture of the BUTTON and BUTTON_SELECT nodes for the selected row (0x80116D9C).
 *
 * ROM: 0x800DA2C0 (2316 bytes)
 */
#include "pp_rt.h"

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
        if (pp_ld_s32(0x80116D0Cu) == 0)
            return;
        n = 0;
        for (j = 0; j < pp_ld_s16(0x80116D9Cu); j++)
            {
                if (pp_ld_s32(0x80116D14u + (u32)j * 4u) != 0)
                    n++;
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 16), pp_ai(0x8011650Cu + 28 * 64u + 48 /*.pos*/), pp_ai(12));
        pp_st_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/) + 6.2831855f * pp_ld_f32(0x8002EB94u));
        if (6.2831855f < pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/))
            pp_st_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/) - 6.2831855f);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011650Cu + 28 * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 0 * 4u, -1.6e2f);
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 2 * 4u, 225.0f);
        sel_y = 75.0f - ((f32)n * 165.0f) / (f32)(pp_ld_s16(0x80149D9Cu) - 1);
        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, sel_y);
        if (pp_ld_s32(0x80116D10u) == 0)
            {
                y = pp_ld_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u);
                speed = pp_ld_f32(0x8015273Cu);
                if (speed < (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        speed = (fabsf(y - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f;
                        if (!(speed < 5.4e2f))
                            speed = 5.4e2f;
                        if (!(1.8e2f < speed))
                            speed = 1.8e2f;
                    }
                if (pp_ld_f32(_fp + 16 + 1 * 4u) + speed * pp_ld_f32(0x8002EB94u) < y)
                    {
                        pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + speed * pp_ld_f32(0x8002EB94u));
                        pp_st_f32(0x8015273Cu, speed);
                    }
                else
                    if (y < pp_ld_f32(_fp + 16 + 1 * 4u) - speed * pp_ld_f32(0x8002EB94u))
                        {
                            pp_st_f32(0x8011650Cu + 28 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) - speed * pp_ld_f32(0x8002EB94u));
                            pp_st_f32(0x8015273Cu, speed);
                        }
                    else
                        {
                            pp_st_f32(0x8015273Cu, 1.8e2f);
                        }
            }
        pp_call_v(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(0x8011650Cu + 28 * 64u + 8 /*.ang*/)), pp_ai(0x8011650Cu + 28 * 64u + 12 /*.mat*/));
        pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(1.5707964f), pp_ai(0x8011650Cu + 28 * 64u + 12 /*.mat*/));
        pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(0x8011650Cu + 28 * 64u + 12 /*.mat*/), pp_ai(0x8011650Cu + 28 * 64u + 12 /*.mat*/), pp_af(0.4f));
        yi = pp_f2i_s32(sel_y * 1.33f + (f32)(n * 40));
        for (i = 0; i < 14; i++)
            {
                if (i == pp_ld_s16(0x80116D9Cu))
                    {
                        if (pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) < 3.1415927f)
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) + 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (3.1415927f < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/))
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, 3.1415927f);
                        if (pp_ld_s32(0x80116D10u) != 0)
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/))
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) - 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) < 0.0f)
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, 0.0f);
                        if (pp_ld_s32(0x80116D10u) != 0)
                            pp_st_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/, 0.0f);
                    }
                pp_st_f32(0x8011650Cu + (u32)(i + 14) * 64u + 8 /*.ang*/, pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011650Cu + (u32)i * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x8011650Cu + (u32)(i + 14) * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 16), pp_ai(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/), pp_ai(12));
                pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, (f32)yi);
                pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 2 * 4u, 3.0e2f);
                if (pp_ld_s32(0x80116D10u) == 0)
                    {
                        speed = pp_ld_f32(0x80152740u);
                        if (speed < (fabsf(pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                            {
                                speed = (fabsf(pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) - pp_ld_f32(_fp + 16 + 1 * 4u)) * 6.0e1f) / 1.0e1f;
                                if (!(speed < 5.4e2f))
                                    speed = 5.4e2f;
                            }
                        if (pp_ld_f32(_fp + 16 + 1 * 4u) + speed * pp_ld_f32(0x8002EB94u) < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u))
                            {
                                flag = 0;
                                pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) + speed * pp_ld_f32(0x8002EB94u));
                            }
                        else
                            if (pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) < pp_ld_f32(_fp + 16 + 1 * 4u) - speed * pp_ld_f32(0x8002EB94u))
                                {
                                    flag = 0;
                                    pp_st_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 16 + 1 * 4u) - speed * pp_ld_f32(0x8002EB94u));
                                }
                        pp_st_f32(0x80152740u, speed);
                    }
                pp_st_f32(0x8011650Cu + (u32)(i + 14) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                pp_st_f32(0x8011650Cu + (u32)(i + 14) * 64u + 48 /*.pos*/ + 1 * 4u, (pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) * 31.0f) / 3.0e1f);
                pp_st_f32(0x8011650Cu + (u32)(i + 14) * 64u + 48 /*.pos*/ + 2 * 4u, 3.1e2f);
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f), pp_ai(0x8011650Cu + (u32)i * 64u + 12 /*.mat*/));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(0x8011650Cu + (u32)(i + 14) * 64u + 8 /*.ang*/) - 1.5707964f), pp_ai(0x8011650Cu + (u32)(i + 14) * 64u + 12 /*.mat*/));
                if (1.5707964f < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 8 /*.ang*/))
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x80121048u), pp_ai(_fp + 40), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                else
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(0x80121058u), pp_ai(_fp + 40), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                if (1.4e2f < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) || pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) < -1.6e2f)
                    pp_st_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/, 0);
                else
                    if (1.0e2f < pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u))
                        pp_st_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/, pp_f2i_u8(255.0f - ((pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) - 1.0e2f) * 255.0f) / 4.0e1f));
                    else
                        if (pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) < -1.2e2f)
                            pp_st_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/, pp_f2i_u8(255.0f - ((-1.2e2f - pp_ld_f32(0x8011650Cu + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u)) * 255.0f) / 4.0e1f));
                        else
                            pp_st_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/, 255);
                pp_st_u8(_fp + 44 + 3 /*.a*/, pp_ld_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/));
                pp_st_u8(0x8011650Cu + (u32)(i + 14) * 64u + 60 /*.alpha*/, pp_ld_u8(_fp + 44 + 3 /*.a*/));
                pp_copy(0x8012E700u + (u32)(s16)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/) * 68u + 60 /*.color*/, _fp + 44, 4u);
                pp_copy(0x8012E700u + (u32)(s16)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/) * 68u + 60 /*.color*/, _fp + 44, 4u);
                if (pp_ld_s32(0x80116D14u + (u32)i * 4u) == 0)
                    {
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                        pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                        pp_st_u8(0x8011650Cu + (u32)i * 64u + 60 /*.alpha*/, 0);
                    }
                else
                    {
                        if (pp_ld_u8(_fp + 44 + 3 /*.a*/) == 0)
                            {
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                            }
                        else
                            {
                                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)i * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x8011650Cu + (u32)(i + 14) * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                            }
                        yi = (s32)((f32)yi - 4.0e1f);
                    }
            }
        if (flag == 1)
            pp_st_f32(0x80152740u, 0.0f);
        pp_st_s32(0x80116D10u, 0);
    }
}

PPRet pp_thunk_options_menu_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_options_menu_anim();
    return r;
}
const PPPortInfo pp_info_options_menu_anim = { "options_menu_anim", 0x800DA2C0u, "", 'v', 32, pp_thunk_options_menu_anim, 'g' };
