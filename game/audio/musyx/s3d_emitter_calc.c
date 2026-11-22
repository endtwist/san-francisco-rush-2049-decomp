/*
 * s3d_emitter_calc — MusyX 3D sound: works out an emitter's volume, doppler
 * and pan.
 *
 * Loops over every listener (list at 0x8004FD54). A listener within the
 * emitter's maximum distance adds to the volume: its gain times a fall-off
 * between the emitter's minimum and maximum volume, shaped by a curve factor
 * over distance / maximum distance. Unless the emitter is silenced (flag
 * 0x80000), the doppler factor comes from the relative speed along the line
 * between emitter and listener against the listener's speed of sound. The
 * emitter position is moved into the listener's frame with salApplyMatrix():
 * the front/back part is scaled by the listener's front and back ranges, and
 * the normalised x and y give the pan. Volume is summed over the listeners;
 * pan x, y and z are averaged over them. Results: *vol, *dop (1.0 if none),
 * *px, *py, *pz.
 *
 * ROM: 0x8001C860 (1084 bytes)
 *
 * dc-const: 8002D900=3C888889   (the 1/60 s step, a rodata word compiled in)
 * dc-direct: 0x80024BF0=audio/musyx/salApplyMatrix.c, 0x80024C9C=audio/musyx/salNormalizeVector.c
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_s3d.h"
#include "native/nat_thunk.h"
#include "rom_calls.h"

void pp_s3d_emitter_calc(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz);
void pp_salApplyMatrix(const f32 *mat, const f32 *in, f32 *out);
f32 pp_salNormalizeVector(f32 *vec);

/* s3d_emitter_calc @ 0x8001C860: volume, doppler and pan of emitter `e` over all listeners. `pz` is the mean front/back share, `px` / `py`
 * the means of the normalised side and up components; they stay as they were when there is no listener. */
void pp_s3d_emitter_calc(const Emitter *e, f32 *vol, f32 *dop, f32 *px, f32 *py, f32 *pz)
{
    f32 vec[3];                              /* the 12 bytes the original kept in its frame, handed to the sal* callees */
    const f32 step = 0.016666668f;           /* 1/60 s (rodata word 0x8002D900) */
    f32 zsum = 0.0f, ax = 0.0f, ay = 0.0f;
    const S3dListener *l;
    u32 n = 0;
    memset(vec, 0, sizeof vec);
    *vol = 0.0f;
    *dop = 1.0f;
    for (l = nat_s3d_listener(s3d.listeners); l != NULL; l = l->next, n++) {
        f32 dx = e->pos[0] - l->pos[0];
        f32 dy = e->pos[1] - l->pos[1];
        f32 dz = e->pos[2] - l->pos[2];
        f32 d = sqrtf(dx * dx + dy * dy + dz * dz);
        f32 maxd = e->max_dist, t, c, mn, g;
        u32 fl;
        if (!(d <= maxd))
            continue;
        t = d / maxd;
        c = e->curve;
        mn = e->vol_min;
        g = 1.0f - ((1.0f - c) * t + (c * t) * t);
        *vol = *vol + l->gain * (mn + (e->vol_max - mn) * g);
        fl = e->flags;
        if (fl & 0x80000u)
            continue;
        if ((fl & 8u) || (l->flags & 1u)) {
            f32 vx = l->vel[0] - e->vel[0];
            f32 vy = l->vel[1] - e->vel[1];
            f32 vz = l->vel[2] - e->vel[2];
            f32 dv = sqrtf(vx * vx + vy * vy + vz * vz);
            if (0.0f < dv) {
                f32 nx = (e->pos[0] + e->vel[0] * step) - (l->pos[0] + l->vel[0] * step);
                f32 ny = (e->pos[1] + e->vel[1] * step) - (l->pos[1] + l->vel[1] * step);
                f32 nz = (e->pos[2] + e->vel[2] * step) - (l->pos[2] + l->vel[2] * step);
                f32 d2 = sqrtf(nx * nx + ny * ny + nz * nz);
                f32 sp = l->speed;
                if (d2 < d)
                    *dop = sp / (sp - dv);
                else
                    *dop = sp / (sp + dv);
            }
        }
        if (d == 0.0f)
            continue;
        pp_salApplyMatrix(l->matrix, e->pos, vec);
        {
            f32 z = vec[2];
            if (0.0f <= z) {
                f32 fr = l->front;
                zsum = (f32)(zsum + (z < fr ? (f64)(z / fr) : 1.0));
            } else {
                f32 bk = l->back;
                zsum = (f32)(zsum + (-bk < z ? (f64)(z / bk) : -1.0));
            }
            if (!(vec[0] == 0.0 && vec[1] == 0.0 && z == 0.0f))
                pp_salNormalizeVector(vec);
            ax = ax + vec[0];
            ay = ay + vec[1];
        }
    }
    if (n) {
        f32 fn = (f32)n;                     /* cvt.s.w + 2^32 when negative: u32 -> float */
        *px = ax / fn;
        *py = ay / fn;
        *pz = zsum / fn;
    }
}

PPRet pp_thunk_s3d_emitter_calc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 vol = nt_rdf(a[1].v.i), dop = nt_rdf(a[2].v.i), px = nt_rdf(a[3].v.i), py = nt_rdf(a[4].v.i), pz = nt_rdf(a[5].v.i);
    pp_s3d_emitter_calc((const Emitter *)nat_obj_at(NAT_SID_Emitter, a[0].v.i), &vol, &dop, &px, &py, &pz);
    nt_wrf(a[1].v.i, vol);
    nt_wrf(a[2].v.i, dop);
    nt_wrf(a[3].v.i, px);
    nt_wrf(a[4].v.i, py);
    nt_wrf(a[5].v.i, pz);
    return r;
}
const PPPortInfo pp_info_s3d_emitter_calc = { "s3d_emitter_calc", 0x8001C860u, "iiiiii", 'v', 32, pp_thunk_s3d_emitter_calc, 'o' };
