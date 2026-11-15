/* gamecore/modes/ghost.c — ghost input recording/playback, decompiled.
 *
 * ghost_frame 0x800E5D64 1296 B hand (T1)
 *   validation: (a) live: write watchpoint on the ghost buffer during an
 *   emulator GHOST RACE fired at PC 0x800E6098 (the stream0 `sb`), and the
 *   streams in the RDRAM dump decode to the car's gear/steer/gas fields
 *   (docs/048); (b) tools/modes/gen_ghost_fixtures.py runs the ROM code in
 *   mipsemu on randomised car/ghost state (record + playback + rate-
 *   conversion paths) and test.sh requires byte-identical car/ghost state.
 */
#include <math.h>
#include "ghost.h"

u32 ghost_record_addr(s32 car)
{
    u32 p = gc_r32(GHOST_SLOT_TABLE + 4u * (u32)car);
    if (p == 0) return 0;
    return gc_r32(gc_r32(gc_r32(p) + 0x28));
}

/* cvt.w.s with FCSR.RM = round-toward-zero followed by the compiler's
 * float->unsigned fix-up (0x800E6128..0x800E61A0). Out-of-int32-range inputs
 * take the "invalid" path; those are reproduced per the instruction sequence
 * but were not exercised by the differential fixtures (docs/048). */
static u32 f32_to_u32_rz(f32 x)
{
    if (!(x != x) && x < 2147483648.0f && x >= -2147483648.0f) {
        s32 v = (s32)x;                  /* truncation */
        return v < 0 ? 0xFFFFFFFFu : (u32)v;
    } else {
        f32 y = x - 2147483648.0f;
        if (!(y != y) && y < 2147483648.0f && y >= -2147483648.0f)
            return (u32)(s32)y | 0x80000000u;
        return 0xFFFFFFFFu;
    }
}

/* rodata constants, values read from RDRAM (0x80124490 = 0x3CA3D70A,
 * 0x80124494 = 0x3C888889); used as literals so the port does not depend on
 * the main segment's rodata being present in the mirror. */
#define GHOST_DT_PAL  0.02f
#define GHOST_DT_NTSC (1.0f / 60.0f)

static s32 ghost_rate_check(u32 gr, f32 dt, f32 ghost_rate, s32 mod, s32 ret)
{
    const f32 g = gc_rf32(gr + 0x34);
    s32 n;
    if (dt == g) return 0;
    if (!(ghost_rate == g)) return 0;
    n = gc_rs32(GHOST_FRAMECOUNT);
    if (n < 0) n = (s32)(0u - (u32)n);      /* negu (INT_MIN stays INT_MIN) */
    return (n % mod == 2) ? ret : 0;        /* div: remainder has dividend's sign */
}

s32 ghost_frame(s32 car, u32 dt_out)
{
    const f32 dt = gc_rf32(GHOST_DT_ADDR);
    const u32 c = GHOST_CAR_BASE + (u32)car * GHOST_CAR_STRIDE;
    u32 gr, buf, idx, cap;
    s8 mode;
    gc_wf32(dt_out, dt);
    if (gc_rs8(GHOST_DISABLE_FLAG) != 0) return 0;
    if (gc_r32(GHOST_SLOT_TABLE + 4u * (u32)car) == 0) return 0;
    gr = ghost_record_addr(car);
    mode = gc_rs8(gr + 5);
    if (mode == 0) return 0;

    if (mode > 0) {                                  /* ---- playback ---- */
        s32 r;
        gc_wf32(dt_out, gc_rf32(gr + 0x34));
        r = ghost_rate_check(gr, gc_rf32(GHOST_DT_ADDR), GHOST_DT_PAL, 6, -1);
        if (r) return r;
        idx = gc_r32(gr + 0x50);
        cap = gc_r32(gr + 0x54);
        if (cap == idx) {                            /* ran off the end: neutral controls */
            gc_w8(c + 0x732, 0); gc_w8(c + 0x731, 0);
            gc_wf32(c + 0x720, 0.0f); gc_wf32(c + 0x72C, 0.0f); gc_wf32(c + 0x728, 0.0f);
        } else {
            buf = gc_r32(gr + 0x4C);
            {
                const u8 b0 = gc_r8(buf + idx);
                gc_w8(c + 0x730, (u8)((b0 & 7) - 1));
                gc_w8(c + 0x732, (u8)((b0 & 8) >> 3));
                gc_w8(c + 0x731, (u8)((b0 & 0x10) >> 4));
            }
            gc_wf32(c + 0x720, (f32)gc_rs8(buf + idx + cap) / 127.0f);
            gc_wf32(c + 0x72C, (f32)(gc_r8(buf + idx + 2u * cap) >> 4) / 15.0f);
            gc_wf32(c + 0x728, (f32)(gc_r8(buf + idx + 2u * cap) & 0xF) / 15.0f);
            gc_w32(gr + 0x50, idx + 1);
        }
        return ghost_rate_check(gr, gc_rf32(GHOST_DT_ADDR), GHOST_DT_NTSC, 5, 1);
    }

    /* ---- record (mode < 0) ---- */
    if (gc_rs8(GHOST_NOREC_BASE + (u32)car * 0x3B8u) != 0) return 0;
    idx = gc_r32(gr + 0x50);
    cap = gc_r32(gr + 0x54);
    if (!(idx < cap)) return 0;
    buf = gc_r32(gr + 0x4C);
    gc_w8(buf + idx, (u8)(((u32)(s32)gc_rs8(c + 0x731) << 4) | (u32)(gc_rs8(c + 0x730) + 1) |
                          ((u32)(s32)gc_rs8(c + 0x732) << 3)));
    {
        const f32 s = gc_rf32(c + 0x720) * 127.0f;
        const f32 r = (s < 0.0f) ? gc_rf32(c + 0x720) * 127.0f - 0.5f : gc_rf32(c + 0x720) * 127.0f + 0.5f;
        gc_w8(buf + idx + cap, (u8)(s32)r);         /* trunc.w.s */
    }
    {
        const u32 lo = f32_to_u32_rz(gc_rf32(c + 0x728) * 15.0f + 0.5f);
        const u32 hi = f32_to_u32_rz(gc_rf32(c + 0x72C) * 15.0f + 0.5f);
        gc_w8(buf + idx + 2u * cap, (u8)((lo & 0xFFu) | (hi << 4)));
    }
    gc_w32(gr + 0x50, idx + 1);
    return 0;
}
_Static_assert(sizeof(float) == 4, "f32");
