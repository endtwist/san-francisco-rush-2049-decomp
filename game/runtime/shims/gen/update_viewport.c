/*
 * update_viewport — moves the VI viewport by an offset and rebuilds the VI mode.
 *
 * Adds the offset (x, y) to the viewport rectangle and, when the new edges stay inside the
 * per-TV-type limits (table at 0x8002AFC8), stores the new offsets (0x8002ECB0, 0x8002ECB2); then
 * builds the viewport's VI mode (bv_mode_build, ROM 0x800015F0: a custom OSViMode in one of two buffers,
 * applying the screen geometry, the x and y scale and the field origins, and setting the pending-change counter to 2).
 *
 * ROM: 0x80001F2C  update_viewport
 * Native: the VI modes are OSViMode records of the model; the two buffers and the mode in force are `nat_vi` (boot/boot_vi.h), the
 * one builder is boot_vi.c's. The viewport edges, scales and the two float factors are the native globals, the limit table
 * gViewportBoundsTable[gViewportX] (checked) and the per-TV offsets (gViewportOffsetXExtra[gViewportX]) are native tables.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "boot/boot_vi.h"

void pp_update_viewport(s32 x, s32 y);

/* Moves the viewport by (x, y): an axis takes the new offset when the moved edges stay strictly inside the limits of the TV type
 * gViewportX; then the VI mode is rebuilt. Does nothing before the video is set up (no current mode). */
void pp_update_viewport(s32 x, s32 y)
{
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    const gViewportBoundsTable_t *lim;
    const gViewportOffsetXExtra_t *off;
    if (bv_mode_in_force() == NULL)
        return;
    lim = &NAT_AT(gViewportBoundsTable, gViewportX);
    off = &NAT_AT(gViewportOffsetXExtra, gViewportX);
    left = gViewportLeftEdge + x;
    top = gViewportTopEdge + y;
    right = gViewportRightEdge + x + gViewportXOverflow;
    bottom = gViewportBottomEdge + y + gViewportYOverflow;
    if (left > lim->left_min && left < lim->left_max && right > lim->right_min && right < lim->right_max)
        gViewportScaleX = (s16)((s16)(off->unk_4 >> 16) + x);
    if (top > lim->top_min && top < lim->top_max && bottom > lim->bottom_min && bottom < lim->bottom_max)
        gViewportScaleY = (s16)((s16)off->unk_6 + y);
    bv_mode_build();
}

PPRet pp_thunk_update_viewport(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_update_viewport((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_update_viewport = { "update_viewport", 0x80001F2Cu, "ii", 'v', 32, pp_thunk_update_viewport, 'g' };
