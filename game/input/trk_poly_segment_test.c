/*
 * trk_poly_segment_test — tests a segment against one track polygon and returns the crossing point.
 *
 * p1 and p2 are the segment ends in world space, poly is a track polygon record (up to 15 vertex indices, run-length coded,
 * into the vertex table at 0x8015201C; the polygon's nine frame values are scaled by 2^-14 into a 3x3 matrix, mat). Both
 * points are moved into the polygon's frame; if p1 is below the polygon plane or p2 above it the result is 0. Otherwise the segment
 * is cut at the plane, and the crossing is tested against every polygon edge. Returns 1 with the crossing point in out (world
 * space), -1 with the nearest edge point in vcOut when the crossing lies outside an edge by less than rad2 (and flag is not
 * positive), else 0. outIdx receives the polygon's last vertex index. The helpers are lsq, trk_edge_near (nearest point
 * on an edge), trk_vidx_decode (run-length vertex index list) and trk_poly_mat.
 *
 * Native: poly is a CollPoly record, the vertices and the index stream are typed views of the loaded collision data (g_verts, g_vidx:
 * loader-owned, the registry thunk gathers the entries the polygon names), the points and the results are float arrays. The helpers that
 * were private copies are the converted functions trk_vidx_decode (track), trk_poly_mat (track), trk_edge_near (race) and the math
 * functions mat3_mul_vec3 / vec3_mul_mat3, called directly. The index list holds up to 15 entries plus a run of 32 (idx[48]); an
 * index past it, or a vertex count below 2, is a fault (the original read its own frame there).
 *
 * ROM: 0x800AD734 (1452 bytes)  trk_poly_segment_test
 * ROM: 0x800AD4C8 (264 bytes)  trk_edge_near
 * ROM: 0x800AD5D0 (128 bytes)  trk_vidx_decode
 * ROM: 0x800AD650 (228 bytes)  trk_poly_mat
 */
#include <stdlib.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_thunk_b6.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"
#undef trk_edge_near      /* rom_calls.h names every ROM function as a call macro; these are the converted functions */
#undef trk_vidx_decode
#undef trk_poly_mat
#undef trk_poly_segment_test

/* one vertex of the collision data: three s16 and the u16 that holds the low five bits of each coordinate */
typedef struct TrkVert { s16 x, y, z; u16 w; } TrkVert;

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);
void pp_trk_poly_mat(const s16 *frame, f32 *out);
s32 trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol);
s16 pp_trk_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, s32 flag, f32 *vc_out,
                             f32 *mat, f32 rad2, const TrkVert *verts, const u8 *vidx);

#define IDX_MAX 48

/* The three vectors the rotation callees see (p1 and p2 in the polygon's frame, and the offset they are made from). The callees
 * mat3_mul_vec3 / vec3_mul_mat3 are still ROM-address calls: they read and write these in the native state, so the vectors live in
 * one buffer that the thunk aliases to the words of the original frame (nat_alias_*) and the shims keep in step. Converted callees
 * take the pointers directly: the buffer becomes three locals and the shims go. */
static struct { f32 a[3]; f32 b[3]; f32 rel[3]; } fr;

static void callee_mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat)
{
    u32 av = nat_map_n64(vec), ao = nat_map_n64(out), am = nat_map_n64(mat);
    nat_alias_flush();
    mat3_mul_vec3(av, ao, am);
    nat_alias_refresh();
}

static void callee_vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat)
{
    u32 av = nat_map_n64(vec), ao = nat_map_n64(out), am = nat_map_n64(mat);
    nat_alias_flush();
    vec3_mul_mat3(av, ao, am);
    nat_alias_refresh();
}

/* the position of a vertex: 27 bits of fraction-of-1/32 per axis, the low five bits of x, y, z in w */
static void vert_pos(const TrkVert *v, f32 *out)
{
    out[0] = (f32)((v->x << 5) + ((v->w & 31744) >> 10)) * 0.03125f;
    out[1] = (f32)((v->y << 5) + ((v->w & 992) >> 5)) * 0.03125f;
    out[2] = (f32)((v->z << 5) + (v->w & 31)) * 0.03125f;
}

/* trk_poly_segment_test @ 0x800AD734: the segment p1..p2 against the polygon; 1 with the crossing in `out`, -1 with the nearest edge
 * point in `vc_out` (crossing outside an edge by less than rad2, flag not positive), else 0. */
s16 pp_trk_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, s32 flag, f32 *vc_out,
                             f32 *mat, f32 rad2, const TrkVert *verts, const u8 *vidx)
{
    s16 idx[IDX_MAX];
    f32 origin[3];       /* vertex 0 of the polygon */
    f32 *rel = fr.rel;   /* a point relative to the origin, then an edge direction */
    f32 *a = fr.a;       /* p1 in the polygon's frame */
    f32 *b = fr.b;       /* p2 in the polygon's frame */
    f32 vert[3];         /* the current vertex */
    f32 prev[3];         /* the previous vertex (x, z) */
    f32 d[3];
    s32 k;
    u32 n;
    s32 res;
    f32 t;
    f32 c;

    memset(idx, 0, sizeof idx);
    res = 1;
    pp_trk_poly_mat(poly->body, mat);
    n = (u32)(poly->cnt & 15);
    *out_idx = (s16)trk_vidx_decode(vidx + poly->off, (s32)n, idx);
    vert_pos(&verts[(u16)idx[0]], origin);
    rel[0] = p1[0] - origin[0];
    rel[1] = p1[1] - origin[1];
    rel[2] = p1[2] - origin[2];
    callee_mat3_mul_vec3(rel, a, mat);
    if (a[1] < 0.0f)
        return 0;
    rel[0] = p2[0] - origin[0];
    rel[1] = p2[1] - origin[1];
    rel[2] = p2[2] - origin[2];
    callee_mat3_mul_vec3(rel, b, mat);
    if (b[1] > 0.0f)
        return 0;
    rel[0] = b[0] - a[0];
    rel[1] = b[1] - a[1];
    rel[2] = b[2] - a[2];
    if (rel[1] > 0.0f)
        return 0;
    if (rel[1] < 0.0f) {
        t = a[1] / rel[1];
        a[0] = a[0] - rel[0] * t;
        a[1] = a[1] - rel[1] * t;
        a[2] = a[2] - rel[2] * t;
    }
    vert_pos(&verts[(u16)idx[nat_index((long long)n - 1, IDX_MAX, __LINE__)]], vert);
    c = (vert[2] - a[2]) * vert[0] - (vert[0] - a[0]) * vert[2];
    if (c < (f32)0) {
        if (flag > 0)
            return 0;
        if (trk_edge_near(vert, a, vc_out, rad2) == 0)
            return 0;
        res = -1;
        goto done;
    }
    vert_pos(&verts[(u16)idx[1]], vert);
    c = a[2] * vert[0] - a[0] * vert[2];
    if (c < (f32)0) {
        if (flag > 0)
            return 0;
        if (trk_edge_near(vert, a, vc_out, rad2) == 0)
            return 0;
        res = -1;
        goto done;
    }
    for (k = 2; (u32)k < n; k++) {
        prev[0] = vert[0];
        prev[2] = vert[2];
        vert_pos(&verts[(u16)idx[nat_index(k, IDX_MAX, __LINE__)]], vert);
        rel[0] = vert[0] - prev[0];
        rel[1] = 0.0f;
        rel[2] = vert[2] - prev[2];
        d[0] = a[0] - prev[0];
        d[1] = 0.0f;
        d[2] = a[2] - prev[2];
        c = d[2] * rel[0] - d[0] * rel[2];
        if (c < (f32)0) {
            if (flag > 0)
                return 0;
            if (trk_edge_near(rel, d, vc_out, rad2) == 0)
                return 0;
            res = -1;
            goto done;
        }
    }
done:
    callee_vec3_mul_mat3(a, out, mat);
    out[0] = out[0] + origin[0];
    out[1] = out[1] + origin[1];
    out[2] = out[2] + origin[2];
    return (s16)res;
}

/* The thunk gathers what the function reads from the state: the points and the polygon record, the index stream of the polygon, and
 * the vertices its indices name (the table itself is loader data of unknown length); results are written back by word. */
PPRet pp_thunk_trk_poly_segment_test(const PPArg *args)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 ad_p1 = args[0].v.i, ad_p2 = args[1].v.i, ad_out = args[2].v.i, ad_poly = args[3].v.i, ad_idx = args[4].v.i;
    u32 ad_vc = args[6].v.i, ad_mat = args[7].v.i;
    u32 vidx_base = g_vidx, verts_base = nat_map_n64(g_verts);
    f32 p1[3], p2[3], out[3], vc[3], mat[9], vc0[3];
    CollPoly poly;
    s16 out_idx;
    u8 *stream;
    TrkVert *verts;
    s16 tmp[IDX_MAX];
    u32 n, i, hi = 0;
    s32 k;

    for (k = 0; k < 3; k++) {
        p1[k] = nt_get_f32(ad_p1 + 4 * (u32)k);
        p2[k] = nt_get_f32(ad_p2 + 4 * (u32)k);
        out[k] = nt_get_f32(ad_out + 4 * (u32)k);
        vc0[k] = vc[k] = nt_get_f32(ad_vc + 4 * (u32)k);
    }
    for (k = 0; k < 9; k++)
        mat[k] = nt_get_f32(ad_mat + 4 * (u32)k);
    memset(&poly, 0, sizeof poly);
    poly.type = nt_get_u16(ad_poly + 0);
    poly.cnt = nt_get_u16(ad_poly + 2);
    for (k = 0; k < 9; k++)
        poly.body[k] = nt_get_s16(ad_poly + 4 + 2 * (u32)k);
    poly.off = nt_get_s16(ad_poly + 22);
    out_idx = (s16)nt_get_s16(ad_idx);
    n = (u32)(poly.cnt & 15);
    stream = (u8 *)calloc((size_t)(u16)poly.off + 128u, 1);
    nt_get(vidx_base + (u16)poly.off, stream + (u16)poly.off, 128);
    memset(tmp, 0, sizeof tmp);
    trk_vidx_decode(stream + (u16)poly.off, (s32)n, tmp);
    for (i = 0; i < n && i < IDX_MAX; i++)
        if ((u16)tmp[i] > hi)
            hi = (u16)tmp[i];
    verts = (TrkVert *)calloc((size_t)hi + 1u, sizeof *verts);
    for (i = 0; i < n && i < IDX_MAX; i++) {
        u32 at = verts_base + (u32)(u16)tmp[i] * 8u;
        verts[(u16)tmp[i]].x = nt_get_s16(at + 0);
        verts[(u16)tmp[i]].y = nt_get_s16(at + 2);
        verts[(u16)tmp[i]].z = nt_get_s16(at + 4);
        verts[(u16)tmp[i]].w = nt_get_u16(at + 6);
    }
    memset(&fr, 0, sizeof fr);
    nat_alias_add(&fr, 9, ((pp_sp - 120u) & ~7u) + 32);      /* the vectors of the original frame (its a, b, rel at +32, +44, +56) */
    nat_alias_add(out, 3, ad_out);
    nat_alias_add(mat, 9, ad_mat);
    r.i = (u32)(s32)pp_trk_poly_segment_test(p1, p2, out, &poly, &out_idx, (s32)args[5].v.i, vc, mat, args[8].v.f, verts, stream);
    nat_alias_end();
    nt_put_s16(ad_idx, out_idx);
    for (k = 0; k < 3; k++)
        if (memcmp(&vc[k], &vc0[k], 4) != 0)
            nt_put_f32(ad_vc + 4 * (u32)k, vc[k]);
    free(stream);
    free(verts);
    return r;
}
const PPPortInfo pp_info_trk_poly_segment_test = { "trk_poly_segment_test", 0x800AD734u, "iiiiiiiif", 'i', 16, pp_thunk_trk_poly_segment_test, 'g' };
