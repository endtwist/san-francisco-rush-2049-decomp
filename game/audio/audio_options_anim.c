/*
 * audio_options_anim — animates the audio options screen's rows and selector.
 *
 * Returns at once while s32 0x801105B4 is zero. Each frame, for the four row
 * records at 0x801102B4 (64 bytes each, with a mirrored twin at i + 4): the
 * selected row (0x80110638) opens its angle towards pi at 4 pi per second and
 * the others close it back to 0. Rows are placed at x = -90, z = 300 and y =
 * 100 - 40 * i; their y follows at no more than 180 per second unless the snap
 * flag 0x801105B8 is set. The twin copies the angle, sits at x = 150 and is
 * tilted with mat3_tilt_x(angle - pi / 2). Both get one of two textures
 * depending on whether the angle is past pi / 2, and are shown.
 *
 * Record 8 is the selector: its angle advances 2 pi per second (wrapping), it
 * sits at x = -160, z = 225 and y = selected row y * 225 / 300, eases towards
 * that height at a speed scaled by f32 0x801105BC (between 180 and 540 times
 * it), and is turned with mat3_turn_z, tilted by pi / 2 and scaled by 0.4. The
 * snap flag is cleared at the end.
 *
 * ROM: 0x800D6914 (1260 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_audio_options_anim(void);

void pp_audio_options_anim(void)
{
    PP_FRAME(_fp, 64);
    {
        s32 i;
        s32 name;
        f32 d;
        f32 sel_y;
        f32 k;
        f32 y;
        if (LD(audio_options.rows_built) == 0)
            return;
        y = 1.0e2f;
        for (i = 0; i < 4; i++)
            {
                if (i == LD(audio_options.selected_row))
                    {
                        sel_y = y;
                        if (LD(arr_801102B4, i, ang) < 3.1415927f)
                            ST(arr_801102B4, i, ang, LD(arr_801102B4, i, ang) + 12.566371f * LD(tick_dt));
                        if (3.1415927f < LD(arr_801102B4, i, ang) || LD(audio_options.snap) == 1)
                            ST(arr_801102B4, i, ang, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < LD(arr_801102B4, i, ang))
                            ST(arr_801102B4, i, ang, LD(arr_801102B4, i, ang) - 12.566371f * LD(tick_dt));
                        if (LD(arr_801102B4, i, ang) < 0.0f || LD(audio_options.snap) == 1)
                            ST(arr_801102B4, i, ang, 0.0f);
                    }
                rom_memcpy(0x801102B4u + (u32)i * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
                rom_memcpy(_fp + 48, 0x801102B4u + (u32)i * 64u + 48 /*.pos*/, 12);
                pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                ST(arr_801102B4, i, pos[1], y);
                ST(arr_801102B4, i, pos[2], 3.0e2f);
                if (LD(audio_options.snap) == 0)
                    {
                        if (pp_ld_f32(_fp + 48 + 1 * 4u) + 1.8e2f * LD(tick_dt) < LD(arr_801102B4, i, pos[1]))
                            ST(arr_801102B4, i, pos[1], pp_ld_f32(_fp + 48 + 1 * 4u) + 1.8e2f * LD(tick_dt));
                        if (LD(arr_801102B4, i, pos[1]) < pp_ld_f32(_fp + 48 + 1 * 4u) - 1.8e2f * LD(tick_dt))
                            ST(arr_801102B4, i, pos[1], pp_ld_f32(_fp + 48 + 1 * 4u) - 1.8e2f * LD(tick_dt));
                    }
                ST(arr_801102B4, i + 4, ang, LD(arr_801102B4, i, ang));
                pp_st_f32(0x801102B4u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                ST(arr_801102B4, i + 4, pos[1], LD(arr_801102B4, i, pos[1]));
                ST(arr_801102B4, i + 4, pos[2], LD(arr_801102B4, i, pos[2]));
                mat3_tilt_x(pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f, 0x801102B4u + (u32)i * 64u + 12 /*.mat*/);
                rom_memcpy(0x801102B4u + (u32)(i + 4) * 64u + 12 /*.mat*/, 0x801102B4u + (u32)i * 64u + 12 /*.mat*/, 36);
                if (1.5707964f < LD(arr_801102B4, i, ang))
                    name = MBOX_FindTexture_Err(2148661004u, _fp + 60, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                else
                    name = MBOX_FindTexture_Err(2148661020u, _fp + 60, 0, (s32)(s8)(pp_ld_u8(0x80140BDCu) - 1), 1);
                scene_node_tex_set((s16)pp_ld_s32(0x801102B4u + (u32)i * 64u + 4 /*.handle*/), name, -1);
                scene_node_tex_set((s16)pp_ld_s32(0x801102B4u + (u32)(i + 4) * 64u + 4 /*.handle*/), name, -1);
                scene_node_show(pp_ld_s32(0x801102B4u + (u32)i * 64u + 4 /*.handle*/), 0, 15);
                scene_node_show(pp_ld_s32(0x801102B4u + (u32)(i + 4) * 64u + 4 /*.handle*/), 0, 15);
                y = y - 4.0e1f;
            }
        rom_memcpy(_fp + 48, 0x801102B4u + 8 * 64u + 48 /*.pos*/, 12);
        ST(audio_options.selector.angle, LD(audio_options.selector.angle) + 6.2831855f * LD(tick_dt));
        if (6.2831855f < LD(audio_options.selector.angle))
            ST(audio_options.selector.angle, LD(audio_options.selector.angle) - 6.2831855f);
        rom_memcpy(0x801102B4u + 8 * 64u + 12 /*.mat*/, 0x8011418Cu, 36);
        ST(audio_options.selector.x, -1.6e2f);
        ST(audio_options.selector.z, 225.0f);
        ST(audio_options.selector.y, (sel_y * 225.0f) / 3.0e2f);
        if (LD(audio_options.snap) == 0)
            {
                y = LD(audio_options.selector.y);
                if (pp_ld_f32(0x801543D0u) < (fabsf(y - pp_ld_f32(_fp + 48 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        pp_st_f32(0x801543D0u, (fabsf(y - pp_ld_f32(_fp + 48 + 1 * 4u)) * 6.0e1f) / 1.0e1f);
                        pp_st_f32(0x801543D0u, pp_ld_f32(0x801543D0u) < 5.4e2f * LD(audio_options.speed_scale) ? pp_ld_f32(0x801543D0u) : 5.4e2f * LD(audio_options.speed_scale));
                        pp_st_f32(0x801543D0u, 1.8e2f * LD(audio_options.speed_scale) < pp_ld_f32(0x801543D0u) ? pp_ld_f32(0x801543D0u) : 1.8e2f * LD(audio_options.speed_scale));
                    }
                if (pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(0x801543D0u) * LD(tick_dt) < y)
                    ST(audio_options.selector.y, pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(0x801543D0u) * LD(tick_dt));
                else
                    if (y < pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x801543D0u) * LD(tick_dt))
                        ST(audio_options.selector.y, pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x801543D0u) * LD(tick_dt));
                    else
                        pp_st_f32(0x801543D0u, 1.8e2f * LD(audio_options.speed_scale));
            }
        mat3_turn_z(pp_ld_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/), 0x801102B4u + 8 * 64u + 12 /*.mat*/);
        mat3_tilt_x(1.5707964f, 0x801102B4u + 8 * 64u + 12 /*.mat*/);
        mat3_scale(0x801102B4u + 8 * 64u + 12 /*.mat*/, 0x801102B4u + 8 * 64u + 12 /*.mat*/, 0.4f);
        ST(audio_options.snap, 0);
    }
}

PPRet pp_thunk_audio_options_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_anim();
    return r;
}
const PPPortInfo pp_info_audio_options_anim = { "audio_options_anim", 0x800D6914u, "", 'v', 32, pp_thunk_audio_options_anim, 'g' };
