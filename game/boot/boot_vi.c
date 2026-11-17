/*
 * boot_vi — the game's VI mode and screen geometry set-up.
 *
 * Hand ports. bv_viewport_setup(tvType, modeIndex, width, height) (0x80001B44) and
 * bv_mode_build (0x800015F0), which builds a custom OSViMode from the base mode, the
 * screen geometry and the offsets into one of two buffers (0x8002EC00 / 0x8002EC50,
 * current in 0x8002B014); vi_mode_tick (0x80001D60, in boot_sched.c) sets it two
 * retraces later (0x8002B010 = 2). Also the time helpers bv_time_enable / bv_time_disable
 * (gScTimeEnabled 0x8002AFB0), bv_deadline_set (0x800014F0: deadline = now + seconds * fields per
 * second) and bv_deadline_add (0x8000153C), and an empty function.
 * Globals: 0x8002AFB4 f32 fields per second, 0x8002AFB8 f32 seconds per field (from 0x8002D4C8
 * PAL / 0x8002D4CC NTSC), 0x8002EBF8 tvType, 0x8002EBFA mode index, 0x8002EBFC base OSViMode
 * (0x8002B1B0 + 0x50 * index), 0x8002ECA0..ECA6 base x/y start/end, 0x8002ECA8 / ECAA / ECB0 /
 * ECB2 offsets (per-tvType table 0x8002AFF8, 8 bytes per entry), 0x8002ECAC / ECAE width and height.
 *
 * ROM: 0x80001B44  bv_viewport_setup
 * ROM: 0x800015F0  bv_mode_build
 * ROM: 0x800014F0  bv_deadline_set
 * ROM: 0x8000153C  bv_deadline_add
 */
#include "boot.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

/* 0x800015F0 */
void bv_mode_build(void)
{
    PP_FRAME_ROM(fp, 0x38);
    if (pp_ld_u32(0x8002EBFCu) == 0) return;
    s32 x0 = pp_ld_s16(0x8002ECA0u) + pp_ld_s16(0x8002ECB0u);
    s32 x1 = pp_ld_s16(0x8002ECA4u) + pp_ld_s16(0x8002ECB0u) + pp_ld_s16(0x8002ECA8u);
    s32 y0 = pp_ld_s16(0x8002ECA2u) + pp_ld_s16(0x8002ECB2u);
    s32 y1 = pp_ld_s16(0x8002ECA6u) + pp_ld_s16(0x8002ECB2u) + pp_ld_s16(0x8002ECAAu);
    pp_st_s32(fp + 0x30, x0); pp_st_s32(fp + 0x28, x1); pp_st_s32(fp + 0x2C, y0); pp_st_s32(fp + 0x24, y1);
    f32 sx = (f32)(pp_ld_s16(0x8002ECA4u) - pp_ld_s16(0x8002ECA0u)) / (f32)(x1 - x0);
    pp_st_f32(fp + 0x1C, sx);
    f32 sy = (f32)(pp_ld_s16(0x8002ECA6u) - pp_ld_s16(0x8002ECA2u)) / (f32)(y1 - y0);
    pp_st_f32(fp + 0x18, sy);
    pp_st_u32(fp + 0x34, CI(0x800071D0u, "i", "osSetIntMask", 1, A(1)));
    if (pp_ld_u32(0x8002B014u) == 0x8002EC00u) pp_st_u32(0x8002B014u, 0x8002EC50u);
    else pp_st_u32(0x8002B014u, 0x8002EC00u);
    CI(0x80007C68u, "iii", "memcpy", 3, A(pp_ld_u32(0x8002B014u)), A(pp_ld_u32(0x8002EBFCu)), A(0x50));
    u32 m = pp_ld_u32(0x8002B014u), base = pp_ld_u32(0x8002EBFCu);
    {
        u32 a = pp_ld_u32(m + 0x20), b = pp_ld_u32(base + 0x20);
        f32 fa = (f32)(s32)a; if ((s32)a < 0) fa = fa + 4294967296.0f;
        f32 fb = (f32)(s32)b; if ((s32)b < 0) fb = fb + 4294967296.0f;
        f32 q = fa / fb;
        f32 t = (f32)pp_ld_s32(fp + 0x30) - (1.0f - q) * 5.0f;
        pp_st_s32(fp + 0x30, pp_f2i_s32(t));
    }
    m = pp_ld_u32(0x8002B014u);
    pp_st_u32(m + 0x1C, (u32)pp_ld_s32(fp + 0x30) << 16 | (u32)pp_ld_s32(fp + 0x28));
    {
        f32 v = (f32)pp_ld_s16(0x8002ECACu) * pp_ld_f32(fp + 0x1C);
        v = v * pp_ld_f32(0x8002D4C0u);
        pp_st_u32(pp_ld_u32(0x8002B014u) + 0x20, pp_f2i_u32(v));
    }
    pp_st_u32(pp_ld_u32(0x8002B014u) + 0x30,
              ((u32)pp_ld_s32(fp + 0x2C) & 0x3FF) << 16 | ((u32)pp_ld_s32(fp + 0x24) & 0x3FF));
    pp_st_u32(pp_ld_u32(0x8002B014u) + 0x28, (u32)(pp_ld_s16(0x8002ECACu) << 1));
    {
        f32 v = (f32)pp_ld_s16(0x8002ECAEu) * pp_ld_f32(fp + 0x18);
        v = v * pp_ld_f32(0x8002D4C4u);
        v = v + 16.5f;
        pp_st_u32(fp + 0x20, pp_f2i_u32(v));
    }
    base = pp_ld_u32(0x8002EBFCu);
    if (pp_ld_u32(base + 0x3C) != pp_ld_u32(base + 0x28)) {
        pp_st_u32(pp_ld_u32(0x8002B014u) + 0x3C, (u32)(pp_ld_s16(0x8002ECACu) << 2));
        pp_st_u32(pp_ld_u32(0x8002B014u) + 8, (u32)(pp_ld_s16(0x8002ECACu) << 1));
        pp_st_u32(fp + 0x20, pp_ld_u32(fp + 0x20) >> 1);
    } else {
        pp_st_u32(pp_ld_u32(0x8002B014u) + 0x3C, (u32)(pp_ld_s16(0x8002ECACu) << 1));
        pp_st_u32(pp_ld_u32(0x8002B014u) + 8, (u32)(s32)pp_ld_s16(0x8002ECACu));
    }
    m = pp_ld_u32(0x8002B014u);
    if (pp_ld_u32(m + 4) & 0x40)
        pp_st_u32(m + 0x44, (((u32)pp_ld_s32(fp + 0x2C) + 2) & 0x3FF) << 16 | (((u32)pp_ld_s32(fp + 0x24) + 2) & 0x3FF));
    else
        pp_st_u32(m + 0x44, ((u32)pp_ld_s32(fp + 0x2C) & 0x3FF) << 16 | ((u32)pp_ld_s32(fp + 0x24) & 0x3FF));
    pp_st_u32(fp + 0x20, pp_ld_u32(fp + 0x20) & 0xFFF0);
    m = pp_ld_u32(0x8002B014u);
    pp_st_u32(m + 0x2C, (pp_ld_u32(m + 0x2C) & 0xFFFF0000u) | pp_ld_u32(fp + 0x20));
    pp_st_u32(m + 0x40, (pp_ld_u32(m + 0x40) & 0xFFFF0000u) | pp_ld_u32(fp + 0x20));
    pp_st_u16(0x8002B010u, 2);
    CV(0x80007CA0u, "ii", "osWritebackDCache", 2, A(pp_ld_u32(0x8002B014u)), A(0x50));
    CI(0x800071D0u, "i", "osSetIntMask", 1, A(pp_ld_u32(fp + 0x34)));
}

/* 0x80001B44 viewport_setup(tvType, modeIndex, width, height) */
void bv_viewport_setup(u32 tv, u32 mode, s32 w, s32 h)
{
    PP_FRAME_ROM(fp, 0x18); (void)fp;
    if (tv == 0) {
        pp_st_f32(0x8002AFB4u, 50.0f);
        pp_st_f32(0x8002AFB8u, pp_ld_f32(0x8002D4C8u));
    } else {
        pp_st_f32(0x8002AFB4u, 60.0f);
        pp_st_f32(0x8002AFB8u, pp_ld_f32(0x8002D4CCu));
    }
    pp_st_u16(0x8002EBF8u, (u16)tv);
    pp_st_u16(0x8002EBFAu, (u16)mode);
    pp_st_u32(0x8002EBFCu, mode * 0x50u + 0x8002B1B0u);
    u32 b = pp_ld_u32(0x8002EBFCu);
    pp_st_u16(0x8002ECA0u, (u16)((pp_ld_u32(b + 0x1C) >> 16) & 0x3FF));
    pp_st_u16(0x8002ECA4u, (u16)(pp_ld_u32(b + 0x1C) & 0x3FF));
    pp_st_u16(0x8002ECA2u, (u16)((pp_ld_u32(b + 0x30) >> 16) & 0x3FF));
    pp_st_u16(0x8002ECA6u, (u16)(pp_ld_u32(b + 0x30) & 0x3FF));
    if (pp_ld_u32(0x8002B014u) == 0) {
        u32 e = 0x8002AFF8u + (u32)(pp_ld_s16(0x8002EBF8u) * 8);
        pp_st_u16(0x8002ECA8u, pp_ld_u16(e + 0));
        pp_st_u16(0x8002ECAAu, pp_ld_u16(e + 2));
        pp_st_u16(0x8002ECB0u, pp_ld_u16(e + 4));
        pp_st_u16(0x8002ECB2u, pp_ld_u16(e + 6));
    } else {
        f32 fx = (f32)w / (f32)pp_ld_s16(0x8002ECACu);
        f32 fy = (f32)h / (f32)pp_ld_s16(0x8002ECAEu);
        CV(0x800A7508u, "ff", "viewport_scale", 2, pp_af(fx), pp_af(fy));
    }
    pp_st_u16(0x8002ECACu, (u16)w);
    pp_st_u16(0x8002ECAEu, (u16)h);
    CV(0x800015F0u, "", "vi_mode_build", 0);
}

/* ---- frame timing helpers 0x800013C0..0x800015E4 (gViTickCounter is the
 * scheduler's frame count, sc+0x27C = 0x8002EB64) ------------------------- */
/* 0x800013C0: gScTimeEnabled (0x8002AFB0) = 1;  0x800013DC: = 0 */
void bv_time_enable(void)  { pp_st_u32(0x8002AFB0u, 1); }
void bv_time_disable(void) { pp_st_u32(0x8002AFB0u, 0); }
/* 0x800013D4, 0x800013EC, 0x800014E8, 0x80001534, 0x80001570, 0x800015AC,
 * 0x800015B4, 0x800015E4: `jr ra` (empty in the ROM; 0x800015DC, also empty, is dead and has no port) */
void bv_empty(void) { }
/* 0x800014F0 (f32 seconds): deadline = now + trunc(seconds * fields/s);
 * 0x8002EBA0 = now */
void bv_deadline_set(f32 secs)
{
    s32 now = pp_ld_s32(0x8002EB64u);
    pp_st_s32(0x8002EBA0u, now);
    s32 d = pp_f2i_s32(secs * pp_ld_f32(0x8002AFB4u));
    pp_st_s32(0x8002EB9Cu, d + pp_ld_s32(0x8002EB64u));
}
/* 0x8000153C (f32 seconds): deadline += trunc(seconds * fields/s) */
void bv_deadline_add(f32 secs)
{
    s32 d = pp_f2i_s32(secs * pp_ld_f32(0x8002AFB4u));
    pp_st_s32(0x8002EB9Cu, pp_ld_s32(0x8002EB9Cu) + d);
}
