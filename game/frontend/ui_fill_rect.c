/*
 * ui_fill_rect — fills a rectangle with a colour, clipped to the clip rectangle.
 *
 * Clamps x0, y0, x1, y1 to the clip rectangle (0x8012E60C, 0x8012E668, 0x8012E610, 0x8012E674) and appends the fill commands for the given colour.
 *
 * ROM: 0x8008A46C (472 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_gfx2d.h"
#include "rom_calls.h"
#include "frontend/text_native.h"

void pp_ui_fill_rect(s32 x0, s32 y0, s32 x1, s32 y1, const u8 *color);

void pp_ui_fill_rect(s32 x0, s32 y0, s32 x1, s32 y1, const u8 *color)
{
    if (x0 < ui_clip_x0)
        x0 = ui_clip_x0;
    if (y0 < ui_clip_y0)
        y0 = ui_clip_y0;
    if (x1 > ui_clip_x1)
        x1 = ui_clip_x1;
    if (y1 > ui_clip_y1)
        y1 = ui_clip_y1;
    if (x1 < x0 || y1 < y0)
        return;
    gfx2d_emit(0xE7000000u, 0x00000000u);                                           /* gDPPipeSync */
    gfx2d_emit(0xFA000000u, ((u32)color[0] << 24) | ((u32)color[1] << 16) | ((u32)color[2] << 8) | (u32)color[3]);   /* gDPSetPrimColor */
    ui_fill_alpha.fill_alpha = color[3];
    pp_ui_palette_set(color, -1, -1, 0);
    pp_ui_draw_mode_set(1);
    pp_ui_draw_flags_set(16384);
    gfx2d_emit(0xF6000000u | (((u32)(x1 + 1) & 0x3FFu) << 14) | (((u32)(y1 + 1) & 0x3FFu) << 2),
               (((u32)x0 & 0x3FFu) << 14) | (((u32)y0 & 0x3FFu) << 2));             /* gDPFillRectangle */
    gfx2d_emit(0xE7000000u, 0x00000000u);
    pp_ui_draw_flags_clear(16384);
}

PPRet pp_thunk_ui_fill_rect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ui_fill_rect((s32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i, nat_bytes_view(a[4].v.i, 4));
    return r;
}
const PPPortInfo pp_info_ui_fill_rect = { "ui_fill_rect", 0x8008A46Cu, "iiiii", 'v', 32, pp_thunk_ui_fill_rect, 'g' };
