/*
 * audio_options_anim — animates the audio options screen's rows and selector.
 *
 * Returns at once while the rows are not built (audio_options.rows_built).
 * Each frame, for the four row records (audio_options_row_data, with a mirrored twin at i + 4):
 * the selected row opens its angle towards pi at 4 pi per second and
 * the others close it back to 0. Rows are placed at x = -90, z = 300 and y =
 * 100 - 40 * i; their y follows at no more than 180 per second unless the snap
 * flag is set. The twin copies the angle, sits at x = 150 and is
 * tilted with mat3_tilt_x(angle - pi / 2). Both get one of two textures
 * depending on whether the angle is past pi / 2, and are shown.
 *
 * Record 8 is the selector: its angle advances 2 pi per second (wrapping), it
 * sits at x = -160, z = 225 and y = selected row y * 225 / 300, eases towards
 * that height at a speed scaled by audio_options.speed_scale (between 180 and 540 times
 * it), and is turned with mat3_turn_z, tilted by pi / 2 and scaled by 0.4. The
 * snap flag is cleared at the end.
 *
 * ROM: 0x800D6914 (1260 bytes)
 */
#include <math.h>
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
void scene_node_show(s32 node, s32 mode, u32 views);
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, NlTexture *tex, s32 word);

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

void pp_audio_options_anim(void);

/* The records the function animates are audio_options_row_data[0..7] (rows i and their right-hand twins i + 4) and the selector, which the model
 * holds as audio_options.selector_*: angle, position (x, y, z in a row) and its matrix. A row's previous height is read before the
 * row is placed; the selector's the same. */
void pp_audio_options_anim(void)
{
    AudioOptionsRowData *const option_rows = audio_options_row_data;   /* rows 0..3, their twins 4..7 */
    const char *const texture_open = "BUTTON_SELECT";   /* the row's texture past the half turn */
    const char *const texture_closed = "BUTTON";
    s32 i;
    NlTexture *tex;
    f32 sel_y = 0.0f;
    f32 y;
    f32 prev_y;
    f32 target_y;
    if (audio_options.rows_built == 0)
        return;
    y = 1.0e2f;
    for (i = 0; i < 4; i++) {
        AudioOptionsRowData *row = &option_rows[i];
        AudioOptionsRowData *twin = &option_rows[i + 4];
        if (i == audio_options.selected_row) {
            sel_y = y;
            if (row->ang < 3.1415927f)
                row->ang = row->ang + 12.566371f * tick_dt;
            if (3.1415927f < row->ang || audio_options.snap == 1)
                row->ang = 3.1415927f;
        } else {
            if (0.0f < row->ang)
                row->ang = row->ang - 12.566371f * tick_dt;
            if (row->ang < 0.0f || audio_options.snap == 1)
                row->ang = 0.0f;
        }
        memcpy(row->mat, identity, sizeof identity);
        prev_y = row->anchor_pos[1];
        row->anchor_pos[0] = -9.0e1f;
        row->anchor_pos[1] = y;
        row->anchor_pos[2] = 3.0e2f;
        if (audio_options.snap == 0) {
            if (prev_y + 1.8e2f * tick_dt < row->anchor_pos[1])
                row->anchor_pos[1] = prev_y + 1.8e2f * tick_dt;
            if (row->anchor_pos[1] < prev_y - 1.8e2f * tick_dt)
                row->anchor_pos[1] = prev_y - 1.8e2f * tick_dt;
        }
        twin->ang = row->ang;
        twin->anchor_pos[0] = 1.5e2f;
        twin->anchor_pos[1] = row->anchor_pos[1];
        twin->anchor_pos[2] = row->anchor_pos[2];
        mat3_tilt_x(row->ang - 1.5707964f, (f32 (*)[3])(row->mat));
        memcpy(twin->mat, row->mat, 36);
        if (1.5707964f < row->ang)
            tex = (NlTexture *)pp_MBOX_FindTexture_Err(texture_open, &(s16){0}, 0, (s8)(lang.language - 1), 1);
        else
            tex = (NlTexture *)pp_MBOX_FindTexture_Err(texture_closed, &(s16){0}, 0, (s8)(lang.language - 1), 1);
        pp_scene_node_tex_set((s16)row->handle, tex, -1);
        pp_scene_node_tex_set((s16)twin->handle, tex, -1);
        scene_node_show(row->handle, 0, 15);
        scene_node_show(twin->handle, 0, 15);
        y = y - 4.0e1f;
    }
    prev_y = audio_options.selector_y;
    audio_options.selector_angle = audio_options.selector_angle + 6.2831855f * tick_dt;
    if (6.2831855f < audio_options.selector_angle)
        audio_options.selector_angle = audio_options.selector_angle - 6.2831855f;
    memcpy(audio_options.selector_mat, identity, sizeof identity);
    audio_options.selector_x = -1.6e2f;
    audio_options.selector_z = 225.0f;
    audio_options.selector_y = (sel_y * 225.0f) / 3.0e2f;
    if (audio_options.snap == 0) {
        f32 selector_speed = audio_options_selector_speed;

        target_y = audio_options.selector_y;
        if (selector_speed < (fabsf(target_y - prev_y) * 6.0e1f) / 1.0e1f) {
            selector_speed = (fabsf(target_y - prev_y) * 6.0e1f) / 1.0e1f;
            selector_speed = selector_speed < 5.4e2f * audio_options.speed_scale ? selector_speed : 5.4e2f * audio_options.speed_scale;
            selector_speed = 1.8e2f * audio_options.speed_scale < selector_speed ? selector_speed : 1.8e2f * audio_options.speed_scale;
        }
        if (prev_y + selector_speed * tick_dt < target_y)
            audio_options.selector_y = prev_y + selector_speed * tick_dt;
        else if (target_y < prev_y - selector_speed * tick_dt)
            audio_options.selector_y = prev_y - selector_speed * tick_dt;
        else
            selector_speed = 1.8e2f * audio_options.speed_scale;
        audio_options_selector_speed = selector_speed;
    }
    mat3_turn_z(audio_options.selector_angle, (f32 (*)[3])(audio_options.selector_mat));
    mat3_tilt_x(1.5707964f, (f32 (*)[3])(audio_options.selector_mat));
    mat3_scale((const f32 (*)[3])(audio_options.selector_mat), (f32 (*)[3])(audio_options.selector_mat), 0.4f);
    audio_options.snap = 0;
}
