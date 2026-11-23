/*
 * viewport_setup — the game's VI mode and screen geometry set-up: pp_viewport_setup(tvType, modeIndex, width, height).
 *
 * Picks the tick rate of the TV system (50 Hz for type 0, else 60 Hz) and the matching tick length, remembers the TV type and the mode index, points the viewport
 * at the mode's entry of the VI mode table, takes the four screen edges from the entry's horizontal and vertical start / end words, and
 * either loads the offsets and scales for the TV type from the per-type table (four halfwords per type; no mode buffer yet) or scales the viewport by
 * width / height against the old size (viewport_scale). It then stores the width and height and has bv_mode_build build the custom mode.
 *
 * ROM: 0x80001B44 (size not recorded)  viewport_setup
 * Native: the globals are ticks_per_sec, tick_len, gViewportX / gViewportY (type and mode index), gViewportStruct.mode (the mode entry), the four edges
 * gViewportLeftEdge ... gViewportBottomEdge, the overflows and scales and the stored size. The VI mode table is vi_mode_table, the per-type offset table is
 * gViewportOffsetXExtra (a halfword pair per word); vi_mode_build (bv_mode_build) and viewport_scale are direct calls.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"

void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);
void viewport_scale(f32 x, f32 y);   /* game/camera/viewport_scale.c */
void bv_mode_build(void);            /* boot_vi.c */

#define VI_MODE_COUNT 20            /* entries of vi_mode_table */
#define VIEWPORT_TV_COUNT 49        /* rows of gViewportOffsetXExtra */
#define VIEWPORT_EDGE_MASK 0x3FF    /* a start / end word holds two 10-bit screen coordinates */

void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h)
{
    const OSViMode *entry;

    if (tv == 0) {
        ticks_per_sec = 50.0f;
        tick_len = gViewportFloatC;
    } else {
        ticks_per_sec = 60.0f;
        tick_len = gViewportFloatD;
    }
    gViewportX = (s16)tv;
    gViewportY = (u16)mode;
    entry = &vi_mode_table[nat_idx((s32)mode, VI_MODE_COUNT)];
    gViewportStruct.mode = (OSViMode *)entry;
    gViewportLeftEdge = (s16)((entry->h_start >> 16) & VIEWPORT_EDGE_MASK);
    gViewportRightEdge = (s16)(entry->h_start & VIEWPORT_EDGE_MASK);
    gViewportTopEdge = (s16)((entry->field[0].v_start >> 16) & VIEWPORT_EDGE_MASK);
    gViewportBottomEdge = (s16)(entry->field[0].v_start & VIEWPORT_EDGE_MASK);
    if (gViewportOffsetXExtra[3].word1 == 0) {
        const gViewportOffsetXExtra_t *row = &gViewportOffsetXExtra[nat_idx((s32)gViewportX, VIEWPORT_TV_COUNT)];

        gViewportXOverflow = (s16)(row->word0 >> 16);
        gViewportYOverflow = (s16)row->word0;
        gViewportScaleX = (s16)(row->word1 >> 16);
        gViewportScaleY = (s16)row->word1;
    } else {
        f32 fx = (f32)w / (f32)gViewportScale;
        f32 fy = (f32)h / (f32)gViewportScaleYAlt;

        viewport_scale(fx, fy);
    }
    gViewportScale = (s16)w;
    gViewportScaleYAlt = (s16)h;
    bv_mode_build();
}

PPRet pp_thunk_viewport_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_viewport_setup(a[0].v.i, a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_viewport_setup = { "viewport_setup", 0x80001B44u, "iiii", 'v', 32, pp_thunk_viewport_setup, 'h' };
