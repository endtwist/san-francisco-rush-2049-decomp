/*
 * video_options_draw — draws the VIDEO options screen.
 *
 * Draws the VIDEO options screen: four rows of button models, each with a left
 * and a right copy, and a spinning cursor model. Does nothing unless the rows
 * are built (video_options.rows_built). The row selected in
 * video_options.selected_row turns up to an angle of pi and the others back to
 * 0; the rows are stacked from y = 100 downward in steps of 40 (hidden rows,
 * flagged in video_options_slot_active, take no space). A button shows the
 * BUTTON_SELECT texture once its angle is past pi/2 and BUTTON before that,
 * and its position eases toward the stacked place. The cursor, at the selected
 * row's height, spins at 2*pi per second and is scaled by 0.4. Row scene nodes
 * are shown or hidden with scene_node_show / scene_node_hide. The speed
 * constants come from tick_dt, the frame time.
 *
 * ROM: 0x800B59F0 (1372 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "../audio/nat_frame.h"
#include "rom_calls.h"
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);
#undef scene_node_show
void scene_node_show(s32 node, s32 mode, u32 views);
#undef scene_node_hide
void scene_node_hide(s32 node, s32 mode, u32 views);
#undef mat3_scale
void mat3_scale(const f32 (*src)[3], f32 (*dst)[3], f32 scale);
#undef mat3_tilt_x
void mat3_tilt_x(f32 angle, f32 (*uv)[3]);
#undef mat3_turn_z
void mat3_turn_z(f32 angle, f32 (*uv)[3]);
void pp_scene_node_tex_set(s16 node_index, s32 value, s32 word);
#undef video_options_draw   /* rom_calls.h names the registry call; this file defines the function */

static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };   /* the 3x3 identity the ROM keeps at 0x8011418C */
#define PI_F 3.1415927f
#define HALF_PI_F 1.5707964f
#define TWO_PI_F 6.2831855f
#define TURN_RATE 12.566371f        /* radians per second a button row turns at */
#define ROWS 4                      /* buttons; row i + 4 is the right copy of row i */
#define ALL_VIEWS 15

void video_options_draw(void);

/* The frame of the ROM function (32 bytes): the position the callee memcpy copies out (+16, three floats) and the s16 the texture lookup
 * writes (+28). The calls go through the registry and their recorded effects land in these stack words; they become locals when the callees
 * take pointers. */
#define FRAME_SLOT(off) ((u32 *)NAT_FRAME_SLOT(32, off))

static f32 frame_f32(u32 off)
{
    return nat_bits_f32(*FRAME_SLOT(off));
}

void video_options_draw(void)
{
    f32 sel_y = 0.0f;
    f32 y;
    s32 i;

    if (video_options.rows_built == 0)
        return;
    y = 1.0e2f;
    for (i = 0; i < ROWS; i++) {
        VideoNode *row = &NAT_AT(video_nodes, i);
        VideoNode *right = &NAT_AT(video_nodes, i + ROWS);
        s32 name;

        /* the selected row turns up to pi, the others back to 0 */
        if (i == video_options.selected_row) {
            sel_y = y;
            if (row->ang < PI_F)
                row->ang = row->ang + TURN_RATE * tick_dt;
            if (PI_F < row->ang || video_options.snap_rows == 1)
                row->ang = PI_F;
        } else {
            if (0.0f < row->ang)
                row->ang = row->ang - TURN_RATE * tick_dt;
            if (row->ang < 0.0f || video_options.snap_rows == 1)
                row->ang = 0.0f;
        }
        memcpy(&row->mat[0], identity, sizeof identity);
        rom_memcpy(nat_map_n64(FRAME_SLOT(16)), nat_map_n64(&row->pos[0]), 12);
        row->pos[0] = -9.0e1f;
        row->pos[1] = y;
        row->pos[2] = 3.0e2f;
        if (video_options.snap_rows == 0) {
            /* the button eases from where it was (the saved y) toward the stacked place */
            if (frame_f32(20) + 1.8e2f * tick_dt < row->pos[1])
                row->pos[1] = frame_f32(20) + 1.8e2f * tick_dt;
            if (row->pos[1] < frame_f32(20) - 1.8e2f * tick_dt)
                row->pos[1] = frame_f32(20) - 1.8e2f * tick_dt;
        }
        right->ang = row->ang;
        right->pos[0] = 1.5e2f;
        right->pos[1] = row->pos[1];
        right->pos[2] = row->pos[2];
        mat3_tilt_x(row->ang - HALF_PI_F, (f32 (*)[3])(&row->mat[0]));
        memcpy(&right->mat[0], &row->mat[0], 36);
        /* BUTTON_SELECT once the button is past half way over, BUTTON before */
        name = nat_map_n64(pp_MBOX_FindTexture_Err((const char *)(&button_names[HALF_PI_F < row->ang ? 0 : 16]), &(s16){0}, 0, (s32)(s8)(lang.unk_0_0 - 1), 1));
        pp_scene_node_tex_set((s16)row->node, name, -1);
        pp_scene_node_tex_set((s16)right->node, name, -1);
        if (NAT_AT(video_options_slot_active, i).active == 0) {
            scene_node_hide(row->node, 1, ALL_VIEWS);
            scene_node_hide(right->node, 1, ALL_VIEWS);
        } else {
            scene_node_show(row->node, 0, ALL_VIEWS);
            if (i < 3)
                scene_node_show(right->node, 0, ALL_VIEWS);
            else
                scene_node_hide(right->node, 1, ALL_VIEWS);
            y = y - 4.0e1f;
        }
    }

    /* the cursor model: spins once a second, sits at the selected row's height (scaled to the depth of its own plane) and follows it */
    rom_memcpy(nat_map_n64(FRAME_SLOT(16)), nat_map_n64(&NAT_AT(video_nodes, 8).pos[0]), 12);
    NAT_AT(video_nodes, 8).ang = NAT_AT(video_nodes, 8).ang + TWO_PI_F * tick_dt;
    if (TWO_PI_F < NAT_AT(video_nodes, 8).ang)
        NAT_AT(video_nodes, 8).ang = NAT_AT(video_nodes, 8).ang - TWO_PI_F;
    memcpy(&NAT_AT(video_nodes, 8).mat[0], identity, sizeof identity);
    NAT_AT(video_nodes, 8).pos[0] = -1.6e2f;
    NAT_AT(video_nodes, 8).pos[2] = 225.0f;
    NAT_AT(video_nodes, 8).pos[1] = (sel_y * 225.0f) / 3.0e2f;
    if (video_options.snap_rows == 0) {
        f32 prev_y = frame_f32(20);

        y = NAT_AT(video_nodes, 8).pos[1];
        if (video_options_80152678.selector_step < (fabsf(y - prev_y) * 6.0e1f) / 1.0e1f) {
            f32 step = (fabsf(y - prev_y) * 6.0e1f) / 1.0e1f;

            step = step < 5.4e2f * video_options.speed_scale ? step : 5.4e2f * video_options.speed_scale;
            step = 1.8e2f * video_options.speed_scale < step ? step : 1.8e2f * video_options.speed_scale;
            video_options_80152678.selector_step = step;
        }
        if (prev_y + video_options_80152678.selector_step * tick_dt < y)
            NAT_AT(video_nodes, 8).pos[1] = prev_y + video_options_80152678.selector_step * tick_dt;
        else if (y < prev_y - video_options_80152678.selector_step * tick_dt)
            NAT_AT(video_nodes, 8).pos[1] = prev_y - video_options_80152678.selector_step * tick_dt;
        else
            video_options_80152678.selector_step = 1.8e2f * video_options.speed_scale;
    }
    mat3_turn_z(NAT_AT(video_nodes, 8).ang, (f32 (*)[3])(&NAT_AT(video_nodes, 8).mat[0]));
    mat3_tilt_x(HALF_PI_F, (f32 (*)[3])(&NAT_AT(video_nodes, 8).mat[0]));
    mat3_scale((const f32 (*)[3])(&NAT_AT(video_nodes, 8).mat[0]), (f32 (*)[3])(&NAT_AT(video_nodes, 8).mat[0]), 0.4f);
    video_options.snap_rows = 0;
}

PPRet pp_thunk_video_options_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    video_options_draw();
    return r;
}
const PPPortInfo pp_info_video_options_draw = { "video_options_draw", 0x800B59F0u, "", 'v', 32, pp_thunk_video_options_draw, 'g' };
