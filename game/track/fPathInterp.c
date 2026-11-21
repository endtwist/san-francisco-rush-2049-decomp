/*
 * fPathInterp — interpolates the road surface position and frame inside a road segment.
 *
 * Takes a flag, a segment index idx (the next segment is idx + 1, wrapping at the segment count of the
 * road header), the query position, and outputs the interpolated position and a 3x3 frame. trk_seg_local
 * subtracts a segment origin from the position and rotates it by the segment's basis; mat3_mul_vec3 is
 * the 3x3 matrix times vector helper both use (the file's own copies of the two ROM routines).
 *
 * The segments are a typed parameter (the registry thunk gathers them from the loaded road and
 * registers them at their address). trk_lerp3 is a direct call on the segment vectors and local vectors.
 *
 * dc-direct: 0x800ACBC4=track/trk_lerp3.c
 *
 * ROM: 0x800ACC18 (992 bytes)  fPathInterp
 * ROM: 0x800ACB74  trk_seg_local
 * ROM: 0x800A61B0  mat3_mul_vec3
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "rom_calls.h"

#undef fPathInterp /* rom_calls.h: the registry call macro of this function */
#undef trk_lerp3 /* rom_calls.h: the registry call macro of this function */

void trk_lerp3(const f32 a[3], const f32 b[3], f32 t, f32 out[3]);

void fPathInterp(const RoadSegV *segs, s32 count, s32 flag, u16 idx, const f32 pos[3], f32 outPos[3], f32 outMat[9]);

/* mat3_mul_vec3 @ 0x800A61B0: out = vec (as a row) times the matrix rows */
static void mat3_mul_vec3_row(const f32 *vec, f32 *out, const f32 *mat)
{
    out[0] = (vec[0] * mat[0] + vec[1] * mat[1]) + vec[2] * mat[2];
    out[1] = (vec[0] * mat[3] + vec[1] * mat[4]) + vec[2] * mat[5];
    out[2] = (vec[0] * mat[6] + vec[1] * mat[7]) + vec[2] * mat[8];
}

/* trk_seg_local @ 0x800ACB74 */
static void seg_local(const f32 *origin, const f32 *basis, const f32 *position, f32 *out)
{
    f32 d[3];

    d[0] = position[0] - origin[0];
    d[1] = position[1] - origin[1];
    d[2] = position[2] - origin[2];
    mat3_mul_vec3_row(d, out, basis);
}

void fPathInterp(const RoadSegV *segs, s32 count, s32 flag, u16 idx, const f32 pos[3], f32 outPos[3], f32 outMat[9])
{
    const RoadSegV *r0;
    const RoadSegV *r1;
    s32 next;
    f32 loc[3], f0[3], f1[3], f2[3], p0[3], p1[3], pm[3], fwd0[3], fwd1[3];
    f32 u, v, h0, h1, len, uu, off;
    s32 i;

    (void)flag;
    next = idx + 1 < count ? idx + 1 : 0;
    r0 = &segs[nat_idx(idx, (u32)count)];
    r1 = &segs[nat_idx(next, (u32)count)];
    seg_local(r0->pos, r0->uvs, pos, loc);
    len = loc[0] * (r0->skew1 - r0->skew0) + r0->len0;
    u = (loc[2] - loc[0] * r0->skew0) / len;
    if (loc[0] > 0.0f)
        v = (loc[0] / (loc[2] * r0->w_r1 + r0->w_r0)) * 0.5f + 0.5f;
    else
        v = (loc[0] / (loc[2] * r0->w_l1 + r0->w_l0)) * -0.5f + 0.5f;
    trk_lerp3(r0->fwdL, r0->fwdR, v, fwd0);
    trk_lerp3(r1->fwdL, r1->fwdR, v, fwd1);
    trk_lerp3(fwd0, fwd1, u, f2);
    trk_lerp3(r0->right, r1->right, u, f0);
    f1[0] = f2[1] * f0[2] - f2[2] * f0[1];
    f1[1] = f2[2] * f0[0] - f2[0] * f0[2];
    f1[2] = f2[0] * f0[1] - f2[1] * f0[0];
    for (i = 0; i < 3; i++) {
        outMat[0 * 3 + i] = f0[i];
        outMat[1 * 3 + i] = f1[i];
        outMat[2 * 3 + i] = f2[i];
    }
    for (i = 0; i < 3; i++)
        p0[i] = r0->pos[i] + r0->right[i] * ((v - 0.5f) * r0->half_width);
    for (i = 0; i < 3; i++)
        p1[i] = r1->pos[i] + r1->right[i] * ((v - 0.5f) * r1->half_width);
    trk_lerp3(p0, p1, u, pm);
    h0 = r0->h_l + (r0->h_r - r0->h_l) * v;
    h1 = -(r1->h_l + (r1->h_r - r1->h_l) * v);
    uu = u * u;
    off = (((u * uu) * (h0 + h1) - uu * ((h0 + h0) + h1)) + u * h0) * len;
    for (i = 0; i < 3; i++)
        pm[i] = pm[i] - off * outMat[1 * 3 + i];
    seg_local(pm, outMat, pos, outPos);
}

PPRet pp_thunk_fPathInterp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 hdr = chase_cam_target ? nat_map_n64(chase_cam_target) : 0;
        s32 count = (s32)nt_get_u16(hdr);
        u32 base = g_segs.unk_0;
        RoadSegV *segs = nt_get_segs(base, count);
        f32 pos[3], outPos[3], outMat[9];

        nat_ld_f32v(a[2].v.i, pos, 3);
        nat_ld_f32v(a[3].v.i, outPos, 3);
        nat_ld_f32v(a[4].v.i, outMat, 9);
        nat_foreign_add(base, (u32)count * 132u, segs, (u32)count * 132u, 0, 0, "segments");
        fPathInterp(segs, count, (s32)a[0].v.i, (u16)a[1].v.i, pos, outPos, outMat);
        nat_foreign_remove(segs);
        free(segs);
        nat_st_f32v(a[3].v.i, outPos, 3);
        nat_st_f32v(a[4].v.i, outMat, 9);
    }
    return r;
}
const PPPortInfo pp_info_fPathInterp = { "fPathInterp", 0x800ACC18u, "iiiii", 'v', 32, pp_thunk_fPathInterp, 'g' };
