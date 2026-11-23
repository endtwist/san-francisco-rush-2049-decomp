/*
 * trk_poly_segment_test — tests a segment against one track polygon and returns the crossing point.
 *
 * p1 and p2 are the segment ends in world space, poly is a track polygon record (up to 15 vertex indices, run-length coded,
 * into the vertex table at g_verts; the polygon's nine frame values are scaled by 2^-14 into a 3x3 matrix, mat). Both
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

/* one vertex of the collision data: three s16 and the u16 that holds the low five bits of each coordinate */
typedef struct TrkVert { s16 x, y, z; u16 w; } TrkVert;

s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);
void pp_trk_poly_mat(const s16 *frame, f32 *out);
s32 trk_edge_near(const f32 *e, const f32 *p, f32 *out, f32 tol);
void mat3_mul_vec3(const f32 *vec, f32 *out, const f32 *mat);
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);
s16 pp_trk_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, s32 flag, f32 *vc_out,
                             f32 *mat, f32 rad2, const TrkVert *verts, const u8 *vidx);

#define IDX_MAX 48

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
    f32 rel[3];          /* a point relative to the origin, then an edge direction */
    f32 a[3];            /* p1 in the polygon's frame */
    f32 b[3];            /* p2 in the polygon's frame */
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
    mat3_mul_vec3(rel, a, mat);
    if (a[1] < 0.0f)
        return 0;
    rel[0] = p2[0] - origin[0];
    rel[1] = p2[1] - origin[1];
    rel[2] = p2[2] - origin[2];
    mat3_mul_vec3(rel, b, mat);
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
    } else {
        vert_pos(&verts[(u16)idx[1]], vert);
        c = a[2] * vert[0] - a[0] * vert[2];
        if (c < (f32)0) {
            if (flag > 0)
                return 0;
            if (trk_edge_near(vert, a, vc_out, rad2) == 0)
                return 0;
            res = -1;
        } else {
            for (k = 2; (u32)k < n && res == 1; k++) {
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
                }
            }
        }
    }
    vec3_mul_mat3(a, out, mat);
    out[0] = out[0] + origin[0];
    out[1] = out[1] + origin[1];
    out[2] = out[2] + origin[2];
    return (s16)res;
}

/* The thunk gathers what the function reads from the state: the points and the polygon record, the index stream of the polygon, and
 * the vertices its indices name (the table itself is loader data of unknown length); results are written back by word. */
