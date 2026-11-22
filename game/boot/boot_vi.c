/*
 * boot_vi — the game's VI mode and screen geometry set-up.
 *
 * Hand ports. pp_viewport_setup(tvType, modeIndex, width, height) (0x80001B44) is native (viewport_setup.c) and
 * bv_mode_build (0x800015F0), which builds a custom OSViMode from the base mode and the screen geometry in one of
 * two buffers; vi_mode_tick (0x80001D60, in boot_sched.c) sets it two retraces later. Also the time helpers
 * bv_time_enable / bv_time_disable (gScTimeEnabled), bv_deadline_set (0x800014F0: deadline = now + seconds * fields per
 * second) and bv_deadline_add (0x8000153C), and an empty function.
 *
 * Native: the VI modes are platform objects, not sim state (the same design as update_viewport in
 * runtime/shims/gen/update_viewport.c): an OSViMode record with the libultra layout (80 bytes) is `nat_vi.custom[2]`, the
 * mode in force `nat_vi.current` and the pending-change counter `nat_vi.pending`. The base mode the game selected is a
 * record of the boot data, the table the mode index of viewport_setup picks from (gViewportStruct.unk_0 names its entry);
 * it is read word by word with nat_peek_u32, as viewport_setup does. The screen edges, offsets, scales and the two float
 * factors are the native globals gViewportLeftEdge ... gViewportFloatB. The 80-byte copy of the base mode is a struct copy
 * and the cache write-back of the record is dropped (the native record has no cache). The interrupt-mask pair around the build is gone: no
 * interrupt or thread switch can occur between its two halves (the platform scheduler switches threads at blocking calls only).
 *
 * ROM: 0x800015F0  bv_mode_build
 * ROM: 0x800014F0  bv_deadline_set
 * ROM: 0x8000153C  bv_deadline_add
 */
#include "boot.h"
#include "native/types.h"
#include "native/nat.h"
void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);

typedef struct OSViMode {
    u32 type;
    struct { u32 ctrl, width, burst, vSync, hSync, leap, hStart, xScale, vCurrent; } comRegs;
    struct { u32 origin, yScale, vStart, vBurst, vIntr; } fldRegs[2];
} OSViMode;

/* the platform's VI mode state: the two buffers a viewport mode is built in, the mode in force (NULL before the video is set up) and the
 * number of retraces until it is applied */
typedef struct ViModeState {
    OSViMode custom[2];
    OSViMode *current;
    s16 pending;
} ViModeState;

ViModeState nat_vi;

/* the OSViMode record of the boot data at N64 address `a` (20 words) */
static void vi_mode_read(OSViMode *m, u32 a)
{
    u32 *w = (u32 *)m;
    u32 i;
    for (i = 0; i < sizeof *m / 4; i++)
        w[i] = nat_peek_u32(a + 4 * i);
}

/* 0x800015F0: the viewport's VI mode (a copy of the selected mode with the horizontal start / end, the x and y scales, the field origins and the
 * vertical windows of the current screen rectangle) in the buffer that is not in force */
void bv_mode_build(void)
{
    OSViMode source;
    OSViMode *mode;
    s32 left, top, right, bottom;
    f32 x_ratio, y_ratio;
    u32 vertical_scale;

    if (gViewportStruct.unk_0 == 0) return;
    vi_mode_read(&source, gViewportStruct.unk_0);
    left = gViewportLeftEdge + gViewportScaleX;
    right = gViewportRightEdge + gViewportScaleX + gViewportXOverflow;
    top = gViewportTopEdge + gViewportScaleY;
    bottom = gViewportBottomEdge + gViewportScaleY + gViewportYOverflow;
    x_ratio = (f32)(gViewportRightEdge - gViewportLeftEdge) / (f32)(right - left);
    y_ratio = (f32)(gViewportBottomEdge - gViewportTopEdge) / (f32)(bottom - top);
    nat_vi.current = nat_vi.current == &nat_vi.custom[0] ? &nat_vi.custom[1] : &nat_vi.custom[0];
    mode = nat_vi.current;
    *mode = source;
    left = pp_f2i_s32((f32)left - (1.0f - (f32)mode->comRegs.xScale / (f32)source.comRegs.xScale) * 5.0f);
    mode->comRegs.hStart = ((u32)left << 16) | (u32)right;
    mode->comRegs.xScale = pp_f2i_u32(((f32)gViewportScale * x_ratio) * gViewportFloatA);
    mode->fldRegs[0].vStart = (u32)(((top & 0x3FF) << 16) | (bottom & 0x3FF));
    mode->fldRegs[0].origin = (u32)(gViewportScale << 1);
    vertical_scale = pp_f2i_u32(((f32)gViewportScaleYAlt * y_ratio) * gViewportFloatB + 16.5f);
    if (source.fldRegs[1].origin != source.fldRegs[0].origin) {
        mode->fldRegs[1].origin = (u32)(gViewportScale << 2);
        mode->comRegs.width = (u32)(gViewportScale << 1);
        vertical_scale >>= 1;
    } else {
        mode->fldRegs[1].origin = (u32)(gViewportScale << 1);
        mode->comRegs.width = (u32)(s32)gViewportScale;
    }
    if (mode->comRegs.ctrl & 0x40)
        mode->fldRegs[1].vStart = (u32)((((top + 2) & 0x3FF) << 16) | ((bottom + 2) & 0x3FF));
    else
        mode->fldRegs[1].vStart = (u32)(((top & 0x3FF) << 16) | (bottom & 0x3FF));
    vertical_scale &= 0xFFF0;
    mode->fldRegs[0].yScale = (mode->fldRegs[0].yScale & 0xFFFF0000u) | vertical_scale;
    mode->fldRegs[1].yScale = (mode->fldRegs[1].yScale & 0xFFFF0000u) | vertical_scale;
    nat_vi.pending = 2;
}

/* 0x80001B44 pp_viewport_setup(tvType, modeIndex, width, height): native, game/boot/viewport_setup.c */

/* ---- frame timing helpers 0x800013C0..0x800015E4 (tick is the scheduler's frame count) ---- */
/* 0x800013C0: gScTimeEnabled = 1;  0x800013DC: = 0 */
void bv_time_enable(void)  { gScTimeEnabled = 1; }
void bv_time_disable(void) { gScTimeEnabled = 0; }
/* 0x800013D4, 0x800013EC, 0x800014E8, 0x80001534, 0x80001570, 0x800015AC,
 * 0x800015B4, 0x800015E4: `jr ra` (empty in the ROM; 0x800015DC, also empty, is dead and has no port) */
void bv_empty(void) { }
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
