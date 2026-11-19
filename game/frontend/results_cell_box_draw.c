/*
 * results_cell_box_draw — appends the display-list commands that draw one filled results cell.
 *
 * Writes RDP commands to the 2D list (cursor 0x80149438): pipe sync, a fill-mode setup and a fill colour taken from the four bytes at arg2 (r, g, b, a), then the rectangle fill; the draw-mode cache
 * 0x8014A248 is reset afterwards.
 *
 * ROM: 0x80100D5C (252 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"
#include "native/nat_gfx2d.h"

void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height);

void pp_results_cell_box_draw(s32 x, s32 width, const u8 *color, s32 y, s32 height)
{
    gfx2d_emit(0xE7000000u, 0);                                             /* gDPPipeSync */
    gfx2d_emit(0xEE000000u, 0x00100000u);
    gfx2d_emit(0xFA000000u, (u32)color[3] | ((u32)color[0] << 24) | ((u32)color[1] << 16) | ((u32)color[2] << 8));   /* gDPSetPrimColor */
    gfx2d_emit(0xFCFFFFFFu, 0xFFFDF6FBu);
    gfx2d_emit(0xF6000000u | ((((u32)(x + width)) & 1023u) << 14) | ((((u32)(y + height)) & 1023u) * 4u),
               (((u32)x & 1023u) << 14) | (((u32)y & 1023u) * 4u));         /* gDPFillRectangle */
    ui.draw_mode = -1;
}

PPRet pp_thunk_results_cell_box_draw(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_results_cell_box_draw((s32)a[0].v.i, (s32)a[1].v.i, nat_bytes_view(a[2].v.i, 4), (s32)a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_results_cell_box_draw = { "results_cell_box_draw", 0x80100D5Cu, "iiiii", 'v', 32, pp_thunk_results_cell_box_draw, 'g' };
