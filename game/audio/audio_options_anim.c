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
        if (pp_ld_s32(0x801105B4u) == 0)
            return;
        y = 1.0e2f;
        for (i = 0; i < 4; i++)
            {
                if (i == pp_ld_s32(0x80110638u))
                    {
                        sel_y = y;
                        if (pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) < 3.1415927f)
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) + 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (3.1415927f < pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) || pp_ld_s32(0x801105B8u) == 1)
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/, 3.1415927f);
                    }
                else
                    {
                        if (0.0f < pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/))
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/, pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) - 12.566371f * pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) < 0.0f || pp_ld_s32(0x801105B8u) == 1)
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/, 0.0f);
                    }
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801102B4u + (u32)i * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 48), pp_ai(0x801102B4u + (u32)i * 64u + 48 /*.pos*/), pp_ai(12));
                pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 0 * 4u, -9.0e1f);
                pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, y);
                pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 2 * 4u, 3.0e2f);
                if (pp_ld_s32(0x801105B8u) == 0)
                    {
                        if (pp_ld_f32(_fp + 48 + 1 * 4u) + 1.8e2f * pp_ld_f32(0x8002EB94u) < pp_ld_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u))
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) + 1.8e2f * pp_ld_f32(0x8002EB94u));
                        if (pp_ld_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u) < pp_ld_f32(_fp + 48 + 1 * 4u) - 1.8e2f * pp_ld_f32(0x8002EB94u))
                            pp_st_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) - 1.8e2f * pp_ld_f32(0x8002EB94u));
                    }
                pp_st_f32(0x801102B4u + (u32)(i + 4) * 64u + 8 /*.ang*/, pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/));
                pp_st_f32(0x801102B4u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 0 * 4u, 1.5e2f);
                pp_st_f32(0x801102B4u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 1 * 4u));
                pp_st_f32(0x801102B4u + (u32)(i + 4) * 64u + 48 /*.pos*/ + 2 * 4u, pp_ld_f32(0x801102B4u + (u32)i * 64u + 48 /*.pos*/ + 2 * 4u));
                pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/) - 1.5707964f), pp_ai(0x801102B4u + (u32)i * 64u + 12 /*.mat*/));
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801102B4u + (u32)(i + 4) * 64u + 12 /*.mat*/), pp_ai(0x801102B4u + (u32)i * 64u + 12 /*.mat*/), pp_ai(36));
                if (1.5707964f < pp_ld_f32(0x801102B4u + (u32)i * 64u + 8 /*.ang*/))
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(2148661004u), pp_ai(_fp + 60), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                else
                    name = (s32)pp_call_i(0x800B24ECu, "iiiii", "MBOX_FindTexture_Err", 5, pp_ai(2148661020u), pp_ai(_fp + 60), pp_ai(0), pp_ai((u32)(s32)(s8)(pp_ld_u8(0x80140BDCu) - 1)), pp_ai(1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x801102B4u + (u32)i * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                pp_call_v(0x8008D870u, "iii", "scene_node_tex_set", 3, pp_ai((u32)(s16)pp_ld_s32(0x801102B4u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai((u32)name), pp_ai((u32)-1));
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x801102B4u + (u32)i * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                pp_call_v(0x8008B0D8u, "iii", "scene_node_show", 3, pp_ai((u32)pp_ld_s32(0x801102B4u + (u32)(i + 4) * 64u + 4 /*.handle*/)), pp_ai(0), pp_ai(15));
                y = y - 4.0e1f;
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(_fp + 48), pp_ai(0x801102B4u + 8 * 64u + 48 /*.pos*/), pp_ai(12));
        pp_st_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/, pp_ld_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/) + 6.2831855f * pp_ld_f32(0x8002EB94u));
        if (6.2831855f < pp_ld_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/))
            pp_st_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/, pp_ld_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/) - 6.2831855f);
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801102B4u + 8 * 64u + 12 /*.mat*/), pp_ai(0x8011418Cu), pp_ai(36));
        pp_st_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 0 * 4u, -1.6e2f);
        pp_st_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 2 * 4u, 225.0f);
        pp_st_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, (sel_y * 225.0f) / 3.0e2f);
        if (pp_ld_s32(0x801105B8u) == 0)
            {
                y = pp_ld_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 1 * 4u);
                if (pp_ld_f32(0x801543D0u) < (fabsf(y - pp_ld_f32(_fp + 48 + 1 * 4u)) * 6.0e1f) / 1.0e1f)
                    {
                        pp_st_f32(0x801543D0u, (fabsf(y - pp_ld_f32(_fp + 48 + 1 * 4u)) * 6.0e1f) / 1.0e1f);
                        pp_st_f32(0x801543D0u, pp_ld_f32(0x801543D0u) < 5.4e2f * pp_ld_f32(0x801105BCu) ? pp_ld_f32(0x801543D0u) : 5.4e2f * pp_ld_f32(0x801105BCu));
                        pp_st_f32(0x801543D0u, 1.8e2f * pp_ld_f32(0x801105BCu) < pp_ld_f32(0x801543D0u) ? pp_ld_f32(0x801543D0u) : 1.8e2f * pp_ld_f32(0x801105BCu));
                    }
                if (pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u) < y)
                    pp_st_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) + pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u));
                else
                    if (y < pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u))
                        pp_st_f32(0x801102B4u + 8 * 64u + 48 /*.pos*/ + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x801543D0u) * pp_ld_f32(0x8002EB94u));
                    else
                        pp_st_f32(0x801543D0u, 1.8e2f * pp_ld_f32(0x801105BCu));
            }
        pp_call_v(0x800B5940u, "fi", "mat3_turn_z", 2, pp_af(pp_ld_f32(0x801102B4u + 8 * 64u + 8 /*.ang*/)), pp_ai(0x801102B4u + 8 * 64u + 12 /*.mat*/));
        pp_call_v(0x800B5898u, "fi", "mat3_tilt_x", 2, pp_af(1.5707964f), pp_ai(0x801102B4u + 8 * 64u + 12 /*.mat*/));
        pp_call_v(0x8008B32Cu, "iif", "mat3_scale", 3, pp_ai(0x801102B4u + 8 * 64u + 12 /*.mat*/), pp_ai(0x801102B4u + 8 * 64u + 12 /*.mat*/), pp_af(0.4f));
        pp_st_s32(0x801105B8u, 0);
    }
}

PPRet pp_thunk_audio_options_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_anim();
    return r;
}
const PPPortInfo pp_info_audio_options_anim = { "audio_options_anim", 0x800D6914u, "", 'v', 32, pp_thunk_audio_options_anim, 'g' };
