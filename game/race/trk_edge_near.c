/*
 * trk_edge_near (func_800AD4C8) — is point p within tol of an edge, in the XZ plane.
 *
 * e is the edge vector from the origin (x at 0, z at 2), p the point. The projection of p on e is t = (e.z p.z + p.x e.x) /
 * (e.z^2 + e.x^2). The nearest point of the edge is the start (t < 0), the end (t > 1) or e scaled by t; the start is the
 * constant pair at 0x801141B0 / 0x801141B8, which is zero. The offset from p to the nearest point goes to out (y = 0), and the
 * result is 1 when its squared length is below tol (squared), else 0. out may be e or p: the stores keep the original order
 * (y, x, z) and e.z / p.z are read again after the x store, as the original does.
 *
 * dc-const: 801141B0=00000000,801141B8=00000000   (the constants compiled in)
 *
 * game/track/track_collision.c still has its own emulated-memory copy, trk_edge_near_mem (its caller trk_poly_test, converted
 * later, then calls this one).
 *
 * ROM: 0x800AD4C8 (264 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"
#include "rom_calls.h"
#undef trk_edge_near   /* rom_calls.h: the registry call macro of this function */

s32 trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol);

s32 trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol)
{
    f32 ez = e[2], ex = e[0];
    f32 pz = p[2], px = p[0];
    f32 len2 = ez * ez + ex * ex;
    f32 t = (ez * pz + px * ex) / len2;
    f32 oz, ox;

    if (t < 0.0f) {
        out[1] = 0.0f;
        out[0] = 0.0f - px;
        out[2] = 0.0f - p[2];
    } else if (1.0f < t) {
        out[1] = 0.0f;
        out[0] = ex - px;
        out[2] = e[2] - p[2];
    } else {
        out[1] = 0.0f;
        out[0] = ex * t - px;
        out[2] = e[2] * t - p[2];
    }
    oz = out[2];
    ox = out[0];
    return tol <= oz * oz + ox * ox ? 0 : 1;
}

PPRet pp_thunk_trk_edge_near(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 e[3], p[3], o[3], *out = o;
    u32 ae = a[0].v.i, ap = a[1].v.i, ao = a[2].v.i;
    nat_ld_f32v(ae, e, 3);
    nat_ld_f32v(ap, p, 3);
    nat_ld_f32v(ao, o, 3);
    if (ao == ae) out = e;           /* out is e or p: one object */
    else if (ao == ap) out = p;
    r.i = (u32)trk_edge_near(e, p, out, a[3].v.f);
    nat_st_f32v(ao, out, 3);
    return r;
}
const PPPortInfo pp_info_trk_edge_near = { "trk_edge_near", 0x800AD4C8u, "iiif", 'i', 32, pp_thunk_trk_edge_near, 'h' };
