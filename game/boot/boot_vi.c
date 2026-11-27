/*
 * boot_vi — the game's VI mode and screen geometry set-up.
 *
 * Hand ports. pp_viewport_setup(tvType, modeIndex, width, height) is native (viewport_setup.c) and
 * bv_mode_build, which builds a custom OSViMode from the base mode and the screen geometry in one of
 * two buffers; vi_mode_tick (in boot_sched.c) sets it two retraces later. Also the time helpers
 * bv_time_enable / bv_time_disable (gScTimeEnabled), bv_deadline_set (deadline = now + seconds * fields per
 * second) and bv_deadline_add, and an empty function.
 *
 * Native: the VI modes are OSViMode records of the model (native/types.h, the libultra layout): the two buffers a viewport mode is
 * built in are `nat_vi.custom[2]` (boot/boot_vi.h), the mode in force `nat_vi.current`. The base mode
 * the game selected is the entry of the mode table (vi_mode_table) that the mode index of viewport_setup picks
 * (gViewportStruct.mode names it); the pending-change counter (the high halfword of gViewportOffsetXExtra[3].word0) and the mode in force
 * (gViewportOffsetXExtra[3].word1, nonzero once a mode was built) are the words viewport_setup and vi_mode_tick read. The screen edges, offsets,
 * scales and the two float factors are the native globals gViewportLeftEdge ... gViewportFloatB. The 80-byte copy of the base mode is a struct
 * copy and the cache write-back of the record is dropped (the native record has no cache). The interrupt-mask pair around the build is gone: no
 * interrupt or thread switch can occur between its two halves (the platform scheduler switches threads at blocking calls only).
 *
 * ROM: 0x800015F0  bv_mode_build
 * ROM: 0x800014F0  bv_deadline_set
 * ROM: 0x8000153C  bv_deadline_add
 */
#include "boot/boot_vi.h"
#include "native/nat_bounds.h"
void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);

ViModeState nat_vi;

/* the OSViMode record of the table the game picked its mode from (gViewportStruct.mode, set by viewport_setup); NULL before viewport_setup ran */
const OSViMode *bv_base_mode(void)
{
    return gViewportStruct.mode;
}

/* The mode-in-force word (gViewportOffsetXExtra[3].word1, a word of the viewport table that the game saves and compares) holds a value, not a
 * pointer: the original's word for build buffer i, which this port reproduces as VI_MODE_WORD_FIRST + i * VI_MODE_STRIDE (0 = no mode). */
#define VI_MODE_WORD_FIRST 0x8002EC00u      /* origin: the value the original stores for the first build buffer (its place in memory) */
#define VI_MODE_STRIDE 0x50u                /* the bytes of one OSViMode record: the second buffer's word follows by this much */

/* the mode in force: the buffer the last build left in force. The model word names it, so a state that was loaded (the host pointer is still
 * NULL) has its mode in force as well; no word means the video is not set up. */
OSViMode *bv_mode_in_force(void)
{
    u32 word;

    if (nat_vi.current != NULL) return nat_vi.current;
    word = gViewportOffsetXExtra[3].word1;
    if (word == 0) return NULL;
    if (word == VI_MODE_WORD_FIRST)
        nat_vi.current = &nat_vi.custom[0];
    else if (word == VI_MODE_WORD_FIRST + VI_MODE_STRIDE)
        nat_vi.current = &nat_vi.custom[1];
    else
        nat_vi.current = &nat_vi.foreign;    /* a mode that is neither buffer (a state this game did not make): the build then takes the first buffer */
    return nat_vi.current;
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
    nat_vi.current = bv_mode_in_force() == &nat_vi.custom[0] ? &nat_vi.custom[1] : &nat_vi.custom[0];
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
    gViewportOffsetXExtra[3].word0 = (gViewportOffsetXExtra[3].word0 & 0xFFFFu) | (2u << 16);
    gViewportOffsetXExtra[3].word1 = VI_MODE_WORD_FIRST + VI_MODE_STRIDE * (u32)(nat_vi.current - &nat_vi.custom[0]);
}

/* ROM: 0x80001F2C update_viewport (x, y): moves the viewport by an offset and rebuilds the VI mode. An axis takes the new offset when its moved edges
 * stay strictly inside the limits of the TV type gViewportX (gViewportBoundsTable), the new offsets going to the viewport scale words. Does nothing
 * before the video is set up (no current mode). */
void update_viewport(s32 x, s32 y)
{
    s32 left, top, right, bottom;
    const gViewportBoundsTable_t *limit;
    const gViewportOffsetXExtra_t *offset;

    if (bv_mode_in_force() == NULL) return;
    limit = &NAT_AT(gViewportBoundsTable, gViewportX);
    offset = &NAT_AT(gViewportOffsetXExtra, gViewportX);
    left = gViewportLeftEdge + x;
    top = gViewportTopEdge + y;
    right = gViewportRightEdge + x + gViewportXOverflow;
    bottom = gViewportBottomEdge + y + gViewportYOverflow;
    if (left > limit->left_min && left < limit->left_max && right > limit->right_min && right < limit->right_max)
        gViewportScaleX = (s16)((s16)(offset->word1 >> 16) + x);
    if (top > limit->top_min && top < limit->top_max && bottom > limit->bottom_min && bottom < limit->bottom_max)
        gViewportScaleY = (s16)((s16)offset->word1_low + y);
    bv_mode_build();
}

/* ROM: 0x80001B44 pp_viewport_setup(tvType, modeIndex, width, height): native, game/boot/viewport_setup.c */

/* ---- frame timing helpers (tick is the scheduler's frame count) ---- */
/* ROM: 0x800013C0: gScTimeEnabled = 1;  0x800013DC: = 0 */
void bv_time_enable(void)  { gScTimeEnabled = 1; }
void bv_time_disable(void) { gScTimeEnabled = 0; }
/* ROM: 0x800014F0 (f32 seconds): deadline = now + trunc(seconds * fields/s);
 * gViAccumTotal = now */
void bv_deadline_set(f32 secs)
{
    s32 now = sched.retrace_count;
    s32 d;

    gViAccumTotal = now;
    d = pp_f2i_s32(secs * ticks_per_sec);
    gViAccumTime = d + sched.retrace_count;
}
/* ROM: 0x8000153C (f32 seconds): deadline += trunc(seconds * fields/s) */
void bv_deadline_add(f32 secs)
{
    s32 d = pp_f2i_s32(secs * ticks_per_sec);

    gViAccumTime = gViAccumTime + d;
}

/* ROM: 0x800013F4 viUpdateTime (the frame time helpers of the scheduler's frame count): the ticks since the last call, the accumulated
 * time while the clock runs (gScTimeEnabled) or the elapsed time since the last reset while it is stopped, and the frame delta in
 * seconds with at most five ticks counted */
void viUpdateTime(void)
{
    frame_ticks = (s32)sched.retrace_count - gViLastTick;
    gViLastTick = (s32)sched.retrace_count;
    if (gScTimeEnabled != 0) {
        gViAccumTotal = gViAccumTotal + frame_ticks;
        gViAccumTime = gViAccumTime + frame_ticks;
    } else {
        s32 elapsed = (s32)sched.retrace_count - gViAccumTotal;

        timer_sec = (f32)elapsed * tick_len;
    }
    if (!(frame_ticks < 6)) frame_ticks = 5;
    tick_dt = (f32)frame_ticks * tick_len;
}

/* ROM: 0x80001578 viGetTimeToDeadline: the seconds until the deadline of bv_deadline_set */
f32 viGetTimeToDeadline(void)
{
    s32 remaining = gViAccumTime - (s32)sched.retrace_count;

    return (f32)remaining * tick_len;
}

/* ROM: 0x800015BC viDeadlinePassed: 1 when the deadline has been reached */
s32 viDeadlinePassed(void)
{
    return gViAccumTime - (s32)sched.retrace_count < 1;
}
