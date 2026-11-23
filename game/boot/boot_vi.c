/*
 * boot_vi — the game's VI mode and screen geometry set-up.
 *
 * Hand ports. pp_viewport_setup(tvType, modeIndex, width, height) (0x80001B44) is native (viewport_setup.c) and
 * bv_mode_build (0x800015F0), which builds a custom OSViMode from the base mode and the screen geometry in one of
 * two buffers; vi_mode_tick (0x80001D60, in boot_sched.c) sets it two retraces later. Also the time helpers
 * bv_time_enable / bv_time_disable (gScTimeEnabled), bv_deadline_set (0x800014F0: deadline = now + seconds * fields per
 * second) and bv_deadline_add (0x8000153C), and an empty function.
 *
 * Native: the VI modes are OSViMode records of the model (native/types.h, the libultra layout): the two buffers a viewport mode is
 * built in are `nat_vi.custom[2]` (boot/boot_vi.h), the mode in force `nat_vi.current`. The base mode
 * the game selected is the entry of the mode table (vi_mode_table) that the mode index of viewport_setup picks
 * (gViewportStruct.unk_0 names it); the pending-change counter (the high halfword of gViewportOffsetXExtra[3].unk_0) and the mode in force
 * (gViewportOffsetXExtra[3].unk_4, nonzero once a mode was built) are the words viewport_setup and vi_mode_tick read. The screen edges, offsets,
 * scales and the two float factors are the native globals gViewportLeftEdge ... gViewportFloatB. The 80-byte copy of the base mode is a struct
 * copy and the cache write-back of the record is dropped (the native record has no cache). The interrupt-mask pair around the build is gone: no
 * interrupt or thread switch can occur between its two halves (the platform scheduler switches threads at blocking calls only).
 *
 * ROM: 0x800015F0  bv_mode_build
 * ROM: 0x800014F0  bv_deadline_set
 * ROM: 0x8000153C  bv_deadline_add
 */
#include "boot.h"
#include "boot/boot_vi.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);

ViModeState nat_vi;

#define VI_MODE_TABLE_WORD 0x8002B1B0u      /* the address word of vi_mode_table[0] that viewport_setup stores in gViewportStruct.unk_0 */

/* the OSViMode record of the table the game picked its mode from (gViewportStruct.unk_0 holds the table entry's address word: the table
 * base plus 80 bytes per mode index); NULL before viewport_setup ran */
const OSViMode *bv_base_mode(void)
{
    u32 index;

    if (gViewportStruct.unk_0 == 0) return NULL;
    index = (gViewportStruct.unk_0 - VI_MODE_TABLE_WORD) / 0x50u;
    if (index >= sizeof vi_mode_table / sizeof vi_mode_table[0]) gc_fatal("viewport: VI mode word 0x%08X is not an entry of the mode table", gViewportStruct.unk_0);
    return &vi_mode_table[index];
}

/* 0x800015F0: the viewport's VI mode (a copy of the selected mode with the horizontal start / end, the x and y scales, the field origins and the
 * vertical windows of the current screen rectangle) in the buffer that is not in force */
void bv_mode_build(void)
{
    const OSViMode *source = bv_base_mode();
    OSViMode *mode;
    s32 left, top, right, bottom;
    f32 x_ratio, y_ratio;
    u32 vertical_scale;

    if (source == NULL) return;
    left = gViewportLeftEdge + gViewportScaleX;
    right = gViewportRightEdge + gViewportScaleX + gViewportXOverflow;
    top = gViewportTopEdge + gViewportScaleY;
    bottom = gViewportBottomEdge + gViewportScaleY + gViewportYOverflow;
    x_ratio = (f32)(gViewportRightEdge - gViewportLeftEdge) / (f32)(right - left);
    y_ratio = (f32)(gViewportBottomEdge - gViewportTopEdge) / (f32)(bottom - top);
    nat_vi.current = nat_vi.current == &nat_vi.custom[0] ? &nat_vi.custom[1] : &nat_vi.custom[0];
    mode = nat_vi.current;
    *mode = *source;
    left = pp_f2i_s32((f32)left - (1.0f - (f32)mode->x_scale / (f32)source->x_scale) * 5.0f);
    mode->h_start = ((u32)left << 16) | (u32)right;
    mode->x_scale = pp_f2i_u32(((f32)gViewportScale * x_ratio) * gViewportFloatA);
    mode->field[0].v_start = (u32)(((top & 0x3FF) << 16) | (bottom & 0x3FF));
    mode->field[0].origin = (u32)(gViewportScale << 1);
    vertical_scale = pp_f2i_u32(((f32)gViewportScaleYAlt * y_ratio) * gViewportFloatB + 16.5f);
    if (source->field[1].origin != source->field[0].origin) {
        mode->field[1].origin = (u32)(gViewportScale << 2);
        mode->width = (u32)(gViewportScale << 1);
        vertical_scale >>= 1;
    } else {
        mode->field[1].origin = (u32)(gViewportScale << 1);
        mode->width = (u32)(s32)gViewportScale;
    }
    if (mode->ctrl & 0x40)
        mode->field[1].v_start = (u32)((((top + 2) & 0x3FF) << 16) | ((bottom + 2) & 0x3FF));
    else
        mode->field[1].v_start = (u32)(((top & 0x3FF) << 16) | (bottom & 0x3FF));
    vertical_scale &= 0xFFF0;
    mode->field[0].y_scale = (mode->field[0].y_scale & 0xFFFF0000u) | vertical_scale;
    mode->field[1].y_scale = (mode->field[1].y_scale & 0xFFFF0000u) | vertical_scale;
    /* the pending change: two swaps until it is applied (vi_mode_tick), and the mode in force is no longer none */
    gViewportOffsetXExtra[3].unk_0 = (gViewportOffsetXExtra[3].unk_0 & 0xFFFFu) | (2u << 16);
    gViewportOffsetXExtra[3].unk_4 = nat_map_n64(nat_vi.current);
}

/* update_viewport 0x80001F2C (x, y): moves the viewport by an offset and rebuilds the VI mode. An axis takes the new offset when its moved edges
 * stay strictly inside the limits of the TV type gViewportX (gViewportBoundsTable), the new offsets going to the viewport scale words. Does nothing
 * before the video is set up (no current mode). */
void update_viewport(s32 x, s32 y)
{
    s32 left, top, right, bottom;
    const gViewportBoundsTable_t *limit;
    const gViewportOffsetXExtra_t *offset;

    if (nat_vi.current == NULL) return;
    limit = &NAT_AT(gViewportBoundsTable, gViewportX);
    offset = &NAT_AT(gViewportOffsetXExtra, gViewportX);
    left = gViewportLeftEdge + x;
    top = gViewportTopEdge + y;
    right = gViewportRightEdge + x + gViewportXOverflow;
    bottom = gViewportBottomEdge + y + gViewportYOverflow;
    if (left > limit->left_min && left < limit->left_max && right > limit->right_min && right < limit->right_max)
        gViewportScaleX = (s16)((s16)(offset->unk_4 >> 16) + x);
    if (top > limit->top_min && top < limit->top_max && bottom > limit->bottom_min && bottom < limit->bottom_max)
        gViewportScaleY = (s16)((s16)offset->unk_6 + y);
    bv_mode_build();
}

/* 0x80001B44 pp_viewport_setup(tvType, modeIndex, width, height): native, game/boot/viewport_setup.c */

/* ---- frame timing helpers 0x800013C0..0x800015E4 (tick is the scheduler's frame count) ---- */
/* 0x800013C0: gScTimeEnabled = 1;  0x800013DC: = 0 */
void bv_time_enable(void)  { gScTimeEnabled = 1; }
void bv_time_disable(void) { gScTimeEnabled = 0; }
/* 0x800014F0 (f32 seconds): deadline = now + trunc(seconds * fields/s);
 * gViAccumTotal = now */
void bv_deadline_set(f32 secs)
{
    s32 now = sched.retrace_count;
    s32 d;

    gViAccumTotal = now;
    d = pp_f2i_s32(secs * ticks_per_sec);
    gViAccumTime = d + sched.retrace_count;
}
/* 0x8000153C (f32 seconds): deadline += trunc(seconds * fields/s) */
void bv_deadline_add(f32 secs)
{
    s32 d = pp_f2i_s32(secs * ticks_per_sec);

    gViAccumTime = gViAccumTime + d;
}

/* viUpdateTime 0x800013F4 (the frame time helpers of the scheduler's frame count): the ticks since the last call, the accumulated
 * time while the clock runs (gScTimeEnabled) or the elapsed time since the last reset while it is stopped, and the frame delta in
 * seconds with at most five ticks counted */
void viUpdateTime(void)
{
    ticks_02EB98 = (s32)sched.retrace_count - gViLastTick;
    gViLastTick = (s32)sched.retrace_count;
    if (gScTimeEnabled != 0) {
        gViAccumTotal = gViAccumTotal + ticks_02EB98;
        gViAccumTime = gViAccumTime + ticks_02EB98;
    } else {
        s32 elapsed = (s32)sched.retrace_count - gViAccumTotal;

        timer_sec = (f32)elapsed * tick_len;
    }
    if (!(ticks_02EB98 < 6)) ticks_02EB98 = 5;
    tick_dt = (f32)ticks_02EB98 * tick_len;
}

/* viGetTimeToDeadline 0x80001578: the seconds until the deadline of bv_deadline_set */
f32 viGetTimeToDeadline(void)
{
    s32 remaining = gViAccumTime - (s32)sched.retrace_count;

    return (f32)remaining * tick_len;
}

/* viDeadlinePassed 0x800015BC: 1 when the deadline has been reached */
s32 viDeadlinePassed(void)
{
    return gViAccumTime - (s32)sched.retrace_count < 1;
}
