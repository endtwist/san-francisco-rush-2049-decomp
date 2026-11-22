/*
 * trk_poly_test — tests a point against a collision polygon.
 *
 * Decodes the polygon's vertex indices (trk_vidx_decode) and builds its local
 * matrix (trk_poly_mat). The point is moved into the polygon's frame relative
 * to vertex 0; it fails when its height is not above zmin or is above the
 * bound. For each polygon edge (last to first, first to second, then the rest)
 * the cross product sign says which side the point is on; a point outside an
 * edge is accepted only if trk_edge_near finds it within the edge tolerance
 * (unk_80123F70, unk_80123F74, unk_80123F78). Returns 0 when outside, -1 when it is
 * inside only by tolerance and 1 when inside. outIdx receives the vertex count
 * from trk_vidx_decode.
 *
 * The polygon, the vertex table and the in / out vectors are typed parameters (the registry
 * thunk gathers them and registers them at their addresses). The callees are still called
 * through the registry with N64 addresses: a result that lands in a native object is
 * reloaded from the state (nt_reload_f32), one that lands in a frame local of the original
 * is read back from the place the original kept it (nt_frame_base, +0 vector, +12 vertex,
 * +24 / +48 / +36 vectors, +60 the decoded index words). A vertex or edge index outside
 * its table or a vertex count of 0 is a fault.
 *
 * ROM: 0x800C3AD0 (1448 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b5.h"
#include "native/nat_thunk_b6.h"
#include "rom_calls.h"

#undef trk_poly_test /* rom_calls.h: the registry call macro of this function */

s16 trk_poly_test(const CollPoly *poly, const VertV *verts, s32 vert_count, const f32 wp[3], const f32 *q, f32 pt[3], f32 *bound,
                  s16 *outIdx, f32 mat[9], f32 zmin);
s32 (trk_vidx_decode)(const u8 *input, s32 n, s16 *out);     /* the converted decode (track/trk_vidx_decode.c); rom_calls.h names its registry call */

/* the polygon's vertex number k, from the index words the decode callee left in the frame */
static void poly_vert(const VertV *verts, s32 vert_count, u32 fp, u32 k, f32 out[3])
{
    vert_pos(&verts[nat_idx((s32)nt_ld_u16(fp + 60 + k * 2u), (u32)vert_count)], out);
}

s16 trk_poly_test(const CollPoly *poly, const VertV *verts, s32 vert_count, const f32 wp[3], const f32 *q, f32 pt[3], f32 *bound,
                  s16 *outIdx, f32 mat[9], f32 zmin)
{
    u32 fp = nt_frame_base(96);
    s32 res;
    u32 k;
    u32 n;
    f32 c;
    f32 d[3], v[3], w[3], prev[3];

    n = (u32)(poly->cnt & 15);
    res = 1;
    *outIdx = (s16)trk_vidx_decode(g_vidx + poly->off, (s32)n, fp + 60);
    trk_poly_mat(nat_map_n64(poly->body), nat_map_n64(mat));
    nt_reload_f32(mat, 9);
    poly_vert(verts, vert_count, fp, 0, v);
    d[0] = wp[0] - v[0];
    d[1] = wp[1] - v[1];
    d[2] = wp[2] - v[2];
    nat_st_f32v(fp + 0, d, 3);
    mat3_mul_vec3(fp + 0, nat_map_n64(pt), nat_map_n64(mat));
    nt_reload_f32(pt, 3);
    if (pt[1] <= zmin || *bound < pt[1])
        return 0;
    poly_vert(verts, vert_count, fp, nat_idx((s32)n - 1, 15), v);
    c = (v[2] - pt[2]) * v[0] - (v[0] - pt[0]) * v[2];
    if (c < (f32)0) {
        nat_st_f32v(fp + 12, v, 3);
        if (trk_edge_near(fp + 12, nat_map_n64(pt), fp + 24, unk_80123F70) == 0)
            return 0;
        res = -1;
        goto done;
    }
    poly_vert(verts, vert_count, fp, 1, v);
    c = pt[2] * v[0] - pt[0] * v[2];
    if (c < (f32)0) {
        nat_st_f32v(fp + 12, v, 3);
        if (trk_edge_near(fp + 12, nat_map_n64(pt), fp + 24, unk_80123F74) == 0)
            return 0;
        res = -1;
        goto done;
    }
    for (k = 2; k < n; k++) {
        prev[0] = v[0];
        prev[2] = v[2];
        poly_vert(verts, vert_count, fp, k, v);
        d[0] = v[0] - prev[0];
        d[1] = 0.0f;
        d[2] = v[2] - prev[2];
        w[0] = pt[0] - prev[0];
        w[1] = 0.0f;
        w[2] = pt[2] - prev[2];
        c = w[2] * d[0] - w[0] * d[2];
        if (c < (f32)0) {
            nat_st_f32v(fp + 0, d, 3);
            nat_st_f32v(fp + 36, w, 3);
            if (trk_edge_near(fp + 0, fp + 36, fp + 24, unk_80123F78) == 0)
                return 0;
            res = -1;
            goto done;
        }
    }
done:
    *bound = pt[1];
    if (q != NULL && ((poly->type & 15) == 5 || (poly->type & 15) == 6)) {
        poly_vert(verts, vert_count, fp, 0, v);
        d[0] = q[0] - v[0];
        d[1] = q[1] - v[1];
        d[2] = q[2] - v[2];
        nat_st_f32v(fp + 0, d, 3);
        mat3_mul_vec3(fp + 0, fp + 12, nat_map_n64(mat));
        nat_ld_f32v(fp + 12, v, 3);
        if (v[1] <= *bound || v[1] < unk_80123F7C)
            return 0;
    }
    return (s16)res;
}

PPRet pp_thunk_trk_poly_test(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 vert_count = 65536;           /* the decoded indices are u16: the whole range the table can be indexed by (the call does not read the header's count) */
        u32 poly_n64 = a[0].v.i, wp_n64 = a[1].v.i, q_n64 = a[2].v.i, pt_n64 = a[3].v.i, bound_n64 = a[4].v.i, idx_n64 = a[5].v.i, mat_n64 = a[6].v.i;
        CollPoly poly;
        VertV *verts = (VertV *)calloc((size_t)vert_count, sizeof *verts);     /* only the vertices the polygon names are read (below) */
        f32 wp[3], q[3], pt[3], bound, mat[9];
        s16 out_idx = nt_get_s16(idx_n64);
        s32 j;

        poly.type = nt_get_u16(poly_n64);
        poly.cnt = nt_get_u16(poly_n64 + 2);
        for (j = 0; j < 9; j++)
            poly.body[j] = nt_get_s16(poly_n64 + 4 + 2u * (u32)j);
        poly.off = nt_get_u16(poly_n64 + 22);
        {   /* the polygon's decoded vertex indices name the vertices the call reads: the table is read at those only (the whole table is 512 KB) */
            u32 names = (u32)(poly.cnt & 15);
            u8 stream[15 * 3 + 16];
            s16 decoded[15 + 32];
            u32 base = nat_map_n64(g_verts);

            nt_get(g_vidx + poly.off, stream, names * 3 + 16);
            memset(decoded, 0, sizeof decoded);
            (trk_vidx_decode)(stream, (s32)names, decoded);
            for (j = 0; j < (s32)names; j++) {
                u32 v = (u16)decoded[j];
                u32 p = base + 8u * v;

                verts[v].x = nt_get_s16(p);
                verts[v].y = nt_get_s16(p + 2);
                verts[v].z = nt_get_s16(p + 4);
                verts[v].w = nt_get_u16(p + 6);
            }
        }
        nat_ld_f32v(wp_n64, wp, 3);
        if (q_n64)
            nat_ld_f32v(q_n64, q, 3);
        nat_ld_f32v(pt_n64, pt, 3);
        nat_ld_f32v(mat_n64, mat, 9);
        bound = nat_ld_f32(bound_n64);
        nat_foreign_add(poly_n64, sizeof poly, &poly, sizeof poly, 0, 0, "poly");
        nat_foreign_add(pt_n64, sizeof pt, pt, sizeof pt, 0, 0, "pt");
        nat_foreign_add(mat_n64, sizeof mat, mat, sizeof mat, 0, 0, "mat");
        r.i = (u32)(s32)trk_poly_test(&poly, verts, vert_count, wp, q_n64 ? q : NULL, pt, &bound, &out_idx, mat, a[7].v.f);
        nat_foreign_remove(&poly);
        nat_foreign_remove(pt);
        nat_foreign_remove(mat);
        nt_put_s16(idx_n64, out_idx);
        nat_st_f32(bound_n64, bound);
        free(verts);
    }
    return r;
}
const PPPortInfo pp_info_trk_poly_test = { "trk_poly_test", 0x800C3AD0u, "iiiiiiif", 'i', 16, pp_thunk_trk_poly_test, 'g' };
