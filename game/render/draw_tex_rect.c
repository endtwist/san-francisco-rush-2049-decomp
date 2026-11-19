/*
 * draw_tex_rect — draws a clipped textured screen rectangle.
 *
 * Clips (x, y, right, bottom) against the screen clip box (left 0x8012E60C,
 * top 0x8012E668, right 0x8012E610, bottom 0x8012E674), shifting the texture
 * coordinates s, t to follow, and returns when nothing is left. Then appends a
 * texture-rectangle command (0xE4), its two follow-up words (0xE1 with s, t in
 * 5-bit fractions; 0xF1 with the s and t steps) to the display list at
 * 0x80149438. Flag word 0x8012E608 selects the mirrored variants: bit 4 flips
 * horizontally, bit 8 vertically, bit 0x8000 doubles the height and halves
 * the vertical step. When 0x8014A248 is nonzero the rectangle is drawn one pixel
 * larger on the right and bottom with the step in 1024ths or 512ths (copy mode).
 * Used for HUD, menu and font rectangles.
 *
 * ROM: 0x80087110 (1780 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_gfx2d.h"

#define DRAW_FLIP_S 4u          /* ui_draw_flags: mirror horizontally */
#define DRAW_FLIP_T 8u          /* mirror vertically */
#define DRAW_DOUBLE_HEIGHT 0x8000u

void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t);

/* texture rectangle (0xE4) with its two follow-up words (0xE1: s, t as 10.5 fixed point, 0xF1: the s and t steps) */
static void tex_rect_emit(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t_fixed, s32 dsdx, s32 dtdy)
{
    gfx2d_emit(0xE4000000u | (((u32)(right << 2) & 0xFFFu) << 12) | (((u32)(bottom << 2) & 0xFFFu) << 0),
               (((u32)(x << 2) & 0xFFFu) << 12) | (((u32)(y << 2) & 0xFFFu) << 0));
    gfx2d_emit(0xE1000000u, (((u32)(s << 5) & 0xFFFFu) << 16) | ((u32)t_fixed & 0xFFFFu));
    gfx2d_emit(0xF1000000u, (((u32)dsdx & 0xFFFFu) << 16) | ((u32)dtdy & 0xFFFFu));
}

void pp_draw_tex_rect(s32 x, s32 y, s32 right, s32 bottom, s32 s, s32 t)
{
    s32 height;
    s32 step;
    s32 offset;
    s32 texture_edge;
    u32 flip_s;
    u32 flip_t;

    if (x < ui_clip_x0) {
        if (!(ui_draw_flags & DRAW_FLIP_S))
            s = s + (ui_clip_x0 - x);
        x = ui_clip_x0;
    }
    if (y < ui_clip_y0) {
        if (!(ui_draw_flags & DRAW_FLIP_T))
            t = t + (ui_clip_y0 - y);
        y = ui_clip_y0;
    }
    if (right > ui_clip_x1) {
        if (ui_draw_flags & DRAW_FLIP_S)
            s = s - ui_clip_x1 + right;
        right = ui_clip_x1;
    }
    if (bottom > ui_clip_y1) {
        if (ui_draw_flags & DRAW_FLIP_T)
            t = t - ui_clip_y1 + bottom;
        bottom = ui_clip_y1;
    }
    if (right < x || bottom < y)
        return;
    flip_s = ui_draw_flags & DRAW_FLIP_S;
    flip_t = ui_draw_flags & DRAW_FLIP_T;

    if (!ui.draw_mode) {
        /* normal mode: the step is +-4096 across, +-1024 down */
        if (flip_s && flip_t) {
            texture_edge = s + right;
            s = texture_edge - x;
            t = t + (bottom - y);
            tex_rect_emit(x, y, right, bottom, s, t << 5, -4096, -1024);
        } else if (flip_s) {
            texture_edge = s + right;
            s = texture_edge - x;
            tex_rect_emit(x, y, right, bottom, s, t << 5, -4096, 1024);
        } else if (flip_t) {
            t = t + (bottom - y);
            tex_rect_emit(x, y, right, bottom, s, t << 5, 4096, -1024);
        } else {
            tex_rect_emit(x, y, right, bottom, s, t << 5, 4096, 1024);
        }
    } else {
        /* copy mode: the rectangle is one pixel larger on the right and bottom, the step is 1024 or 512 */
        height = bottom - y;
        if (ui_draw_flags & DRAW_DOUBLE_HEIGHT) {
            bottom = bottom + (height + 1);
            step = 512;
            offset = 16;
        } else {
            step = 1024;
            offset = 0;
        }
        if (flip_s && flip_t) {
            texture_edge = s + right;
            s = texture_edge - x;
            t = t + height;
            tex_rect_emit(x, y, right + 1, bottom + 1, s, (t << 5) + offset, -1024, -step);
        } else if (flip_s) {
            texture_edge = s + right;
            s = texture_edge - x;
            tex_rect_emit(x, y, right + 1, bottom + 1, s, t << 5, -1024, step);
        } else if (flip_t) {
            t = t + height;
            tex_rect_emit(x, y, right + 1, bottom + 1, s, (t << 5) + offset, 1024, -step);
        } else {
            tex_rect_emit(x, y, right + 1, bottom + 1, s, t << 5, 1024, step);
        }
    }
}

PPRet pp_thunk_draw_tex_rect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_draw_tex_rect((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_draw_tex_rect = { "draw_tex_rect", 0x80087110u, "iiiiii", 'v', 32, pp_thunk_draw_tex_rect, 'g' };
