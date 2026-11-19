/*
 * viewport_fullscreen_set — sets a single full-screen view.
 *
 * Sets the viewport (0x8011EA30), bounds (0x80149870) and view descriptor
 * 0x8017A510[0] for one full-screen view.
 *
 * Native: viewport 0 is viewports[0], the clip rectangle at 0x80149870 view_rect_full; the call into view_setup goes through the registry
 * with the addresses the address map gives the two records (the callee converts them back).
 *
 * ROM: 0x800A5A40 (252 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef viewport_fullscreen_set   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void viewport_fullscreen_set(void);

/* viewport_fullscreen_set @ 0x800A5A40 */
void viewport_fullscreen_set(void)
{
    u16 width;
    u16 height;

    nviews = 1;
    split_layout = 0;
    /* the horizontal field of view goes in as the word the model holds as unk_80154188.unk_0 (CarData element 6, nav_seg_len), passed
     * as an integer argument exactly as the ROM does (the callee reads the bits as a float) */
    pp_call_v(0x800A5908u, "iiiifffff", "view_setup", 9, pp_ai(0), pp_ai(nat_map_n64(&viewports[0])), pp_ai(nat_map_n64(&view_rect_full)),
              pp_ai(unk_80154188.unk_0), pp_af(0.0f), pp_af((f32)video.width), pp_af((f32)video.height), pp_af((f32)pp_div_s32(video.width, 2)),
              pp_af((f32)pp_div_s32(video.height, 2)));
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
