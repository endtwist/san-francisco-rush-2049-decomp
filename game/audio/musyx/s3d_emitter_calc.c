/* game/audio/musyx/s3d_emitter_calc.c — HAND decompilation (MusyX 3D emitter).
 *   function : s3d_emitter_calc   ROM addr 0x8001C860   size 1084
 *   why      : no C anywhere in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py s3d_emitter_calc).
 *   what     : 3D emitter parameters over every listener of the list at *0x8004FD54
 *              (args: emitter, f32 *vol, f32 *doppler, f32 *pan_x, f32 *pan_y, f32 *pan_z;
 *              the last two are o32 stack words).
 *              Emitter: +0x08 flags, +0x0C pos[3], +0x18 vel[3], +0x24 max distance,
 *              +0x28 max vol, +0x2C min vol, +0x30 curve.  Listener: +0x00 next, +0x08 flags,
 *              +0x0C pos[3], +0x18 vel[3], +0x48 3x4 matrix, +0x78 front / +0x7C back
 *              distance, +0x80 sound speed, +0x84 volume.
 *              Per listener within range (d <= max): vol += lvol * (minv + (maxv - minv) *
 *              (1 - ((1 - c) t + c t^2))), t = d / max; unless emitter flag 0x80000:
 *              doppler (emitter flag 8 or listener flag 1, relative speed > 0) =
 *              speed / (speed -+ |dv|) by comparing the distance one 1/60 s step ahead;
 *              if d != 0 the listener-space position (salApplyMatrix) gives the z pan
 *              (z / front or z / back, clamped to +-1, summed in double) and the x/y pan
 *              from the normalised vector (salNormalizeVector; skipped for the zero vector).
 *              Every listener counts in the average: pan_* = sums / count (u32 -> float).
 *              *vol = 0 and *doppler = 1 first.  Single-precision arithmetic in the ROM
 *              operation order (build with -ffp-contract=off); the z-pan sum is in double.
 */
#include "pp_rt.h"

static f32 sqrt_rom(f32 x)        /* 0x8000E3C0 (sqrtf) */
{
    return pp_call_f(0x8000E3C0u, "f", "sqrtf", 1, pp_af(x));
}

static f32 bits_f32(u32 u) { f32 f; memcpy(&f, &u, 4); return f; }

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_s3d_emitter_calc(u32 e, u32 vol, u32 dop, u32 px, u32 py, u32 pz)
{
    PP_FRAME(fp, 0xC8);
    const u32 vec = fp + 0xA0u;
    const f32 step = bits_f32(0x3C888889u);        /* 1/60 s (lwc1 0x8002D900) */
    f32 zsum = 0.0f, ax = 0.0f, ay = 0.0f;
    u32 l = pp_ld_u32(0x8004FD54u), n = 0;
    pp_st_f32(vol, 0.0f);
    pp_st_f32(dop, 1.0f);
    for (; l; l = pp_ld_u32(l), n++) {
        f32 dx = pp_ld_f32(e + 0x0C) - pp_ld_f32(l + 0x0C);
        f32 dy = pp_ld_f32(e + 0x10) - pp_ld_f32(l + 0x10);
        f32 dz = pp_ld_f32(e + 0x14) - pp_ld_f32(l + 0x14);
        f32 d = sqrt_rom(dx * dx + dy * dy + dz * dz);
        f32 maxd = pp_ld_f32(e + 0x24), t, c, mn, g;
        u32 fl;
        if (!(d <= maxd))
            continue;
        t = d / maxd;
        c = pp_ld_f32(e + 0x30);
        mn = pp_ld_f32(e + 0x2C);
        g = 1.0f - ((1.0f - c) * t + (c * t) * t);
        pp_st_f32(vol, pp_ld_f32(vol) + pp_ld_f32(l + 0x84) * (mn + (pp_ld_f32(e + 0x28) - mn) * g));
        fl = pp_ld_u32(e + 0x08);
        if (fl & 0x80000u)
            continue;
        if ((fl & 8u) || (pp_ld_u32(l + 0x08) & 1u)) {
            f32 vx = pp_ld_f32(l + 0x18) - pp_ld_f32(e + 0x18);
            f32 vy = pp_ld_f32(l + 0x1C) - pp_ld_f32(e + 0x1C);
            f32 vz = pp_ld_f32(l + 0x20) - pp_ld_f32(e + 0x20);
            f32 dv = sqrt_rom(vx * vx + vy * vy + vz * vz);
            if (0.0f < dv) {
                f32 nx = (pp_ld_f32(e + 0x0C) + pp_ld_f32(e + 0x18) * step) - (pp_ld_f32(l + 0x0C) + pp_ld_f32(l + 0x18) * step);
                f32 ny = (pp_ld_f32(e + 0x10) + pp_ld_f32(e + 0x1C) * step) - (pp_ld_f32(l + 0x10) + pp_ld_f32(l + 0x1C) * step);
                f32 nz = (pp_ld_f32(e + 0x14) + pp_ld_f32(e + 0x20) * step) - (pp_ld_f32(l + 0x14) + pp_ld_f32(l + 0x20) * step);
                f32 d2 = sqrt_rom(nx * nx + ny * ny + nz * nz);
                f32 sp = pp_ld_f32(l + 0x80);
                if (d2 < d)
                    pp_st_f32(dop, sp / (sp - dv));
                else
                    pp_st_f32(dop, sp / (sp + dv));
            }
        }
        if (d == 0.0f)
            continue;
        pp_call_v(0x80024BF0u, "iii", "salApplyMatrix", 3, pp_ai(l + 0x48), pp_ai(e + 0x0C), pp_ai(vec));
        {
            f32 z = pp_ld_f32(vec + 8);
            if (0.0f <= z) {
                f32 fr = pp_ld_f32(l + 0x78);
                zsum = (f32)(zsum + (z < fr ? (f64)(z / fr) : 1.0));
            } else {
                f32 bk = pp_ld_f32(l + 0x7C);
                zsum = (f32)(zsum + (-bk < z ? (f64)(z / bk) : -1.0));
            }
            if (!(pp_ld_f32(vec) == 0.0 && pp_ld_f32(vec + 4) == 0.0 && z == 0.0f))
                pp_call_v(0x80024C9Cu, "i", "salNormalizeVector", 1, pp_ai(vec));
            ax = ax + pp_ld_f32(vec);
            ay = ay + pp_ld_f32(vec + 4);
        }
    }
    if (n) {
        f32 fn = (f32)n;                        /* cvt.s.w + 2^32 when negative: u32 -> float */
        pp_st_f32(px, ax / fn);
        pp_st_f32(py, ay / fn);
        pp_st_f32(pz, zsum / fn);
    }
}

PPRet pp_thunk_s3d_emitter_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_s3d_emitter_calc(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, a[5].v.i);
    return r;
}
const PPPortInfo pp_info_s3d_emitter_calc = { "s3d_emitter_calc", 0x8001C860u, "iiiiii", 'v', 32, pp_thunk_s3d_emitter_calc, 'o' };
