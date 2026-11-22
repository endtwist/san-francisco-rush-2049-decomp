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
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "nat_frame.h"
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
#undef mat3_scale
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
#undef mat3_tilt_x
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
#undef mat3_turn_z
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
void pp_audio_options_anim(void);

/* a float the callee left in a word of the frame */
static f32 frame_f32(const u32 *cell)
{
    f32 v;
    memcpy(&v, cell, sizeof v);
    return v;
}

/* The 64-byte records the function animates are arr_801102B4[0..7] (rows i and their right-hand twins i + 4) and the selector, which the model
 * holds as audio_options.selector_*: angle, position (x, y, z in a row) and its matrix. The matrices are only ever handled by the callees
 * (memcpy from the identity at 0x8011418C, mat3_tilt_x, mat3_turn_z, mat3_scale). The frame buffer the original used is a copy of a position
 * (12 bytes at +48, only its y is read back) and the out slot of MBOX_FindTexture_Err (+60). */
void pp_audio_options_anim(void)
{
    s32 i;
    s32 name;
    f32 sel_y = 0.0f;
    f32 y;
    f32 speed_y;
    if (audio_options.rows_built == 0)
        return;
    y = 1.0e2f;
    for (i = 0; i < 4; i++) {
        if (i == audio_options.selected_row) {
            sel_y = y;
            if (arr_801102B4[i].ang < 3.1415927f)
                arr_801102B4[i].ang = arr_801102B4[i].ang + 12.566371f * tick_dt;
            if (3.1415927f < arr_801102B4[i].ang || audio_options.snap == 1)
                arr_801102B4[i].ang = 3.1415927f;
        } else {
            if (0.0f < arr_801102B4[i].ang)
                arr_801102B4[i].ang = arr_801102B4[i].ang - 12.566371f * tick_dt;
            if (arr_801102B4[i].ang < 0.0f || audio_options.snap == 1)
                arr_801102B4[i].ang = 0.0f;
        }
        memcpy(arr_801102B4[i].mat, identity, sizeof identity);
        rom_memcpy(nat_map_n64(NAT_FRAME_SLOT(64, 48)), nat_map_n64(arr_801102B4[i].pos_30), 12);
        arr_801102B4[i].pos_30[0] = -9.0e1f;
        arr_801102B4[i].pos_30[1] = y;
        arr_801102B4[i].pos_30[2] = 3.0e2f;
        if (audio_options.snap == 0) {
            if (frame_f32(NAT_FRAME_SLOT(64, 52)) + 1.8e2f * tick_dt < arr_801102B4[i].pos_30[1])
                arr_801102B4[i].pos_30[1] = frame_f32(NAT_FRAME_SLOT(64, 52)) + 1.8e2f * tick_dt;
            if (arr_801102B4[i].pos_30[1] < frame_f32(NAT_FRAME_SLOT(64, 52)) - 1.8e2f * tick_dt)
                arr_801102B4[i].pos_30[1] = frame_f32(NAT_FRAME_SLOT(64, 52)) - 1.8e2f * tick_dt;
        }
        arr_801102B4[i + 4].ang = arr_801102B4[i].ang;
        arr_801102B4[i + 4].pos_30[0] = 1.5e2f;
        arr_801102B4[i + 4].pos_30[1] = arr_801102B4[i].pos_30[1];
        arr_801102B4[i + 4].pos_30[2] = arr_801102B4[i].pos_30[2];
        mat3_tilt_x(arr_801102B4[i].ang - 1.5707964f, (f32 (*)[3])(arr_801102B4[i].mat));
        memcpy(arr_801102B4[i + 4].mat, arr_801102B4[i].mat, 36);
        if (1.5707964f < arr_801102B4[i].ang)
            name = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)(unk_8011F6E4.unk_28), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1));
        else
            name = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)(unk_8011F6E4.unk_38), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1));
        pp_scene_node_tex_set((s16)arr_801102B4[i].handle, name, -1);
        pp_scene_node_tex_set((s16)arr_801102B4[i + 4].handle, name, -1);
        scene_node_show(arr_801102B4[i].handle, 0, 15);
        scene_node_show(arr_801102B4[i + 4].handle, 0, 15);
        y = y - 4.0e1f;
    }
    rom_memcpy(nat_map_n64(NAT_FRAME_SLOT(64, 48)), nat_map_n64(&audio_options.selector_x), 12);
    audio_options.selector_angle = audio_options.selector_angle + 6.2831855f * tick_dt;
    if (6.2831855f < audio_options.selector_angle)
        audio_options.selector_angle = audio_options.selector_angle - 6.2831855f;
    memcpy(audio_options.selector_mat, identity, sizeof identity);
    audio_options.selector_x = -1.6e2f;
    audio_options.selector_z = 225.0f;
    audio_options.selector_y = (sel_y * 225.0f) / 3.0e2f;
    if (audio_options.snap == 0) {
        speed_y = audio_options.selector_y;
        if (unk_801543D0 < (fabsf(speed_y - frame_f32(NAT_FRAME_SLOT(64, 52))) * 6.0e1f) / 1.0e1f) {
            unk_801543D0 = (fabsf(speed_y - frame_f32(NAT_FRAME_SLOT(64, 52))) * 6.0e1f) / 1.0e1f;
            unk_801543D0 = unk_801543D0 < 5.4e2f * audio_options.speed_scale ? unk_801543D0 : 5.4e2f * audio_options.speed_scale;
            unk_801543D0 = 1.8e2f * audio_options.speed_scale < unk_801543D0 ? unk_801543D0 : 1.8e2f * audio_options.speed_scale;
        }
        if (frame_f32(NAT_FRAME_SLOT(64, 52)) + unk_801543D0 * tick_dt < speed_y)
            audio_options.selector_y = frame_f32(NAT_FRAME_SLOT(64, 52)) + unk_801543D0 * tick_dt;
        else if (speed_y < frame_f32(NAT_FRAME_SLOT(64, 52)) - unk_801543D0 * tick_dt)
            audio_options.selector_y = frame_f32(NAT_FRAME_SLOT(64, 52)) - unk_801543D0 * tick_dt;
        else
            unk_801543D0 = 1.8e2f * audio_options.speed_scale;
    }
    mat3_turn_z(audio_options.selector_angle, (f32 (*)[3])(audio_options.selector_mat));
    mat3_tilt_x(1.5707964f, (f32 (*)[3])(audio_options.selector_mat));
    mat3_scale((const f32 (*)[3])(audio_options.selector_mat), (f32 (*)[3])(audio_options.selector_mat), 0.4f);
    audio_options.snap = 0;
}

PPRet pp_thunk_audio_options_anim(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_audio_options_anim();
    return r;
}
const PPPortInfo pp_info_audio_options_anim = { "audio_options_anim", 0x800D6914u, "", 'v', 32, pp_thunk_audio_options_anim, 'g' };
