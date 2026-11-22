/*
 * viewport_fullscreen_set — sets a single full-screen view.
 *
 * Sets the viewport (0x8011EA30), bounds (0x80149870) and view descriptor
 * 0x8017A510[0] for one full-screen view.
 *
 * Native: viewport 0 is viewports[0], the clip rectangle at 0x80149870 view_rect_full; view_setup is called directly with the two records.
 *
 * ROM: 0x800A5A40 (252 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef viewport_fullscreen_set   /* rom_calls.h names the callers' macro; this file defines the function */
#undef view_setup                /* the converted callee, called directly */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void viewport_fullscreen_set(void);
void view_setup(s32 index, Vp16 *first, Rect16 *bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane);

/* viewport_fullscreen_set @ 0x800A5A40 */
void viewport_fullscreen_set(void)
{
    u16 width;
    u16 height;

    nviews = 1;
    split_layout = 0;
    /* the horizontal field of view is the float of the word the model holds as unk_80154188.unk_0 (CarData element 6, nav_seg_len) */
    view_setup(0, &viewports[0], &view_rect_full, unk_80154188.unk_0_f32, 0.0f, (f32)video.width, (f32)video.height, (f32)pp_div_s32(video.width, 2),
               (f32)pp_div_s32(video.height, 2));
    height = (u16)video.height;
    width = (u16)video.width;
    view_rect_full.left = 0;
    view_rect_full.top = 0;
    arr_8017A510[0].first = &viewports[0];
    arr_8017A510[0].bounds = &view_rect_full;
    view_rect_full.bottom = (s16)height;
    view_rect_full.right = (s16)width;
}

PPRet pp_thunk_viewport_fullscreen_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    viewport_fullscreen_set();
    return r;
}
const PPPortInfo pp_info_viewport_fullscreen_set = { "viewport_fullscreen_set", 0x800A5A40u, "", 'v', 32, pp_thunk_viewport_fullscreen_set, 'g' };
