/*
 * viewport_setup — the game's VI mode and screen geometry set-up: pp_viewport_setup(tvType, modeIndex, width, height).
 *
 * Picks the tick rate of the TV system (50 Hz for type 0, else 60 Hz) and the matching tick length, remembers the TV type and the mode index, points the viewport
 * at the mode's entry of the VI mode table (0x8002B1B0 + 0x50 * mode), takes the four screen edges from the entry's horizontal and vertical start / end words, and
 * either loads the offsets and scales for the TV type from the table at 0x8002AFF8 (8 bytes per type; no mode buffer yet: 0x8002B014 is 0) or scales the viewport by
 * width / height against the old size (viewport_scale). It then stores the width and height and has bv_mode_build (0x800015F0) build the custom mode.
 *
 * ROM: 0x80001B44 (size not recorded)  viewport_setup
 * Native: the globals are ticks_per_sec, tick_len, gViewportX / gViewportY (type and mode index), gViewportStruct (the mode entry's N64 address), the four edges
 * gViewportLeftEdge ... gViewportBottomEdge, the overflows and scales and the stored size. The VI mode table and the per-type offset table are ROM data read
 * through nat_peek_u32 (a table of the boot data block that no native array holds yet); vi_mode_build (bv_mode_build) and viewport_scale are direct calls.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h);
void viewport_scale(f32 x, f32 y);   /* game/camera/viewport_scale.c */
void bv_mode_build(void);            /* boot_vi.c */

/* the u16 at an N64 address of the boot data (the word holds it as the game reads it: the first halfword is the high one) */
static u16 rom_half(u32 addr) { return (u16)(nat_peek_u32(addr & ~3u) >> ((addr & 2u) ? 0 : 16)); }

void pp_viewport_setup(u32 tv, u32 mode, s32 w, s32 h)
{
    u32 b;

    if (tv == 0) {
        ticks_per_sec = 50.0f;
        tick_len = gViewportFloatC;
    } else {
        ticks_per_sec = 60.0f;
        tick_len = gViewportFloatD;
    }
    gViewportX = (s16)tv;
    gViewportY = (u16)mode;
    gViewportStruct.unk_0 = mode * 0x50u + 0x8002B1B0u;
    b = gViewportStruct.unk_0;
    gViewportLeftEdge = (s16)((nat_peek_u32(b + 0x1C) >> 16) & 0x3FF);
    gViewportRightEdge = (s16)(nat_peek_u32(b + 0x1C) & 0x3FF);
    gViewportTopEdge = (s16)((nat_peek_u32(b + 0x30) >> 16) & 0x3FF);
    gViewportBottomEdge = (s16)(nat_peek_u32(b + 0x30) & 0x3FF);
    if (nat_peek_u32(0x8002B014u) == 0) {
        u32 e = 0x8002AFF8u + (u32)((s32)gViewportX * 8);

        gViewportXOverflow = (s16)rom_half(e + 0);
        gViewportYOverflow = (s16)rom_half(e + 2);
        gViewportScaleX = (s16)rom_half(e + 4);
        gViewportScaleY = (s16)rom_half(e + 6);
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
