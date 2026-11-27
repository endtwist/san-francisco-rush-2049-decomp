/*
 * world_raycast — ground and wall ray query against the collision quadtree.
 *
 * Takes a start and an end point, a result matrix, a radius, a snap flag and a polygon type to skip. It finds the
 * grid cell with coll_quad_find, decodes the polygon lists (trk_polylist_decode), tests the candidate polygons and
 * uses fPathInterp and trk_road_tube for road segments and tubes. Returns non-zero when the ray hits something.
 *
 * The start and end points and the result matrix are typed float pointers; the grid is the decoded node table, the
 * polygons and the polygon lists are the big-endian bytes of the road block (a polygon is decoded where the list names it;
 * an index outside its table is a fault). The result is the original's address of the polygon hit (0: none), which the
 * original returns: the road block's origin (heap_payload_origin of the road header) plus the polygon's place in it. The current point, the step, the hit point, the polygon test's outputs (nearest edge point,
 * polygon index, frame matrix), the quadrants and the decoded polygon list are locals; every callee (coll_quad_find,
 * trk_polylist_decode, the polygon segment test, mat3_copy, trk_road_tube, fPathInterp, vec3_normalize) is a direct call
 * with typed arguments.
 *
 * ROM: 0x800ADD58 (3580 bytes)
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "native/types.h"
#include "native/nat_track_u5.h"
#include "native/nat_table.h"
#include "physics/contact_native.h"

u32 heap_payload_origin(const void *payload);   /* the original's address of a heap payload */
const QNode *coll_grid_nodes(const u8 *base, s32 count);   /* physics/coll_native.c: the kept decoded grid of the loaded road */
const RoadSegV *coll_loaded_segments(s32 *count);           /* physics/coll_native.c: the kept decoded segments of the loaded road */



static f32 ray_floor(f32 v)
{
    if (v < 0.0f && (f32)pp_f2i_s32(v) != v)
        return v - 1.0f;
    return v;
}

/* the converted callees, called directly */
const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);
void trk_polylist_decode(const u8 *input, s32 count, u16 *front, u32 marker);
s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);
void mat3_copy(const f32 *src, f32 *dst);
void trk_road_tube(const RoadSegV *segs, s32 count, u16 idx, const f32 position[3], f32 outPosition[3], f32 outMatrix[9], f32 threshold);
void fPathInterp(const RoadSegV *segs, s32 count, s32 flag, u16 idx, const f32 pos[3], f32 outPos[3], f32 outMat[9]);
f32 pp_vec3_normalize(f32 *v);
s16 pp_trk_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, s32 flag, f32 *vc_out, f32 *mat, f32 rad2,
                             const VertV *verts, const u8 *vidx);

u32 world_raycast(const QNode *grid, s32 grid_count, const u8 *polys, s32 poly_count, const u8 *lists,
                  const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType);

#define RAY_IDX_MAX 48          /* vertex indices of one polygon (15 and a run of 32) */
#define RAY_LIST_MAX 256        /* a polygon list has at most 255 entries */
#define RAY_LIST_SLACK 32       /* the decode of an inconsistent run may write this far outside the list */

/* the polygon segment test on the loaded road: the vertices the polygon names (records of the vertex table) and the 128 bytes of its index stream are
 * gathered as typed views */
static s16 ray_poly_segment_test(const f32 *p1, const f32 *p2, f32 *out, const CollPoly *poly, s16 *out_idx, f32 *vc_out, f32 *mat, f32 rad2)
{
    u32 n = (u32)(poly->cnt & 15);
    u32 i, hi = 0;
    u8 *stream = (u8 *)calloc((size_t)(u16)poly->off + 128u, 1);
    s16 tmp[RAY_IDX_MAX];
    VertV *verts;
    s16 result;

    memcpy(stream + (u16)poly->off, g_vidx + (u16)poly->off, 128);
    memset(tmp, 0, sizeof tmp);
    trk_vidx_decode(stream + (u16)poly->off, (s32)n, tmp);
    for (i = 0; i < n && i < RAY_IDX_MAX; i++)
        if ((u16)tmp[i] > hi)
            hi = (u16)tmp[i];
    verts = (VertV *)calloc((size_t)hi + 1u, sizeof *verts);
    for (i = 0; i < n && i < RAY_IDX_MAX; i++) {
        const CollVert *v = NAT_TABLE_RECORD(CollVert, g_verts, (u16)tmp[i], 8u);

        verts[(u16)tmp[i]].x = v->pos[0];
        verts[(u16)tmp[i]].y = v->pos[1];
        verts[(u16)tmp[i]].z = v->pos[2];
        verts[(u16)tmp[i]].w = v->frac;
    }
    result = pp_trk_poly_segment_test(p1, p2, out, poly, out_idx, 0, vc_out, mat, rad2, verts, stream);
    free(stream);
    free(verts);
    return result;
}

/* the original's address of polygon `idx` of the table at `polys` (a place in the road block): the block's origin plus the polygon's offset */
static u32 polygon_origin(const u8 *polys, u32 idx)
{
    const u8 *road = (const u8 *)chase_cam_target;

    return heap_payload_origin(road) + (u32)(polys - road) + idx * 24u;
}

u32 world_raycast(const QNode *grid, s32 grid_count, const u8 *polys, s32 poly_count, const u8 *lists,
                  const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType)
{
    u32 best = 0;
    CollPoly best_poly;
    const CollPoly *bestp = NULL;
    u16 bestIdx = 0;
    const QNode *node, *endNode;
    s16 quad = 0, endQuad = 0;
    f32 cur[3], d[3], hit[3] = { 0.0f, 0.0f, 0.0f };
    f32 road_out[3] = { 0.0f, 0.0f, 0.0f };       /* the polygon test's nearest edge point; the road callees' output position */
    f32 poly_mat[9] = { 0.0f };                   /* the frame of the polygon found */
    s16 poly_idx = 0;
    u16 ids_buf[RAY_LIST_MAX + 2 * RAY_LIST_SLACK] = { 0 };
    u16 *ids = ids_buf + RAY_LIST_SLACK;
    f32 t;
    s16 minx, maxx, minz, maxz, mx, mz;
    s32 i;

    cur[0] = start[0];
    cur[1] = start[1];
    cur[2] = start[2];
    node = coll_quad_find(grid, grid_count, grid, (s16)pp_f2i_s32(ray_floor(cur[0])), (s16)pp_f2i_s32(ray_floor(cur[2])), &quad);
    if (node == NULL)
        return 0;
    endNode = coll_quad_find(grid, grid_count, grid, (s16)pp_f2i_s32(ray_floor(end[0])), (s16)pp_f2i_s32(ray_floor(end[2])), &endQuad);
    for (;;) {
        const QNode *q = &grid[nat_idx((s32)(node - grid), (u32)grid_count)];
        u32 off;
        s32 moved = 0;

        mx = (s16)(q->x0 + q->x1);
        if (mx < 0)
            mx++;
        mz = (s16)(q->y0 + q->y1);
        if (mz < 0)
            mz++;
        mx = (s16)(mx >> 1);
        mz = (s16)(mz >> 1);
        minx = (s16)((quad & 1) ? (s32)mx : (s32)q->x0);
        maxx = (s16)((quad & 1) ? (s32)q->x1 : (s32)mx);
        minz = (s16)((quad & 2) ? (s32)q->y0 : (s32)mz);
        maxz = (s16)((quad & 2) ? (s32)mz : (s32)q->y1);
        off = q->child[nat_idx((s32)quad, 4)];
        if (q->mask & (16 << quad))
            off = off | 65536;
        if (off != 0) {
            s32 n = lists[nat_idx((s32)off, U5_LIST_BYTES)];

            trk_polylist_decode(lists + off + 1, n, ids, (u32)-1);
            for (i = 0; i < n; i++) {
                u32 idx = ids[i];
                CollPoly candidate;
                const CollPoly *poly = &candidate;
                u32 poly_n = polygon_origin(polys, idx);

                coll_poly_decode(polys + 24 * nat_idx((s32)idx, (u32)poly_count), &candidate);
                if ((poly->type & 15) == 15 || (poly->type & 15) == skipType)
                    continue;
                if (ray_poly_segment_test(cur, end, hit, poly, &poly_idx, road_out, poly_mat, radius * radius) != 0) {
                    if (hit[0] < (f32)(s32)minx || (f32)(s32)maxx <= hit[0] || hit[2] < (f32)(s32)minz || (f32)(s32)maxz <= hit[2])
                        continue;
                    end[0] = hit[0];
                    end[1] = hit[1];
                    end[2] = hit[2];
                    mat3_copy(poly_mat, mat);
                    best = poly_n;
                    best_poly = candidate;
                    bestp = &best_poly;
                    bestIdx = (u16)poly_idx;
                }
            }
        }
        if (best != 0) {
            if (snap != 0) {
                if (bestp->type & 8192) {
                    s32 count;
                    const RoadSegV *segs = coll_loaded_segments(&count);

                    trk_road_tube(segs, count, bestIdx, end, road_out, mat, 2.5e2f);
                } else if (bestp->type & 4096) {
                    s32 count;
                    const RoadSegV *segs = coll_loaded_segments(&count);

                    fPathInterp(segs, count, (s32)best, bestIdx, end, road_out, mat);
                    pp_vec3_normalize(mat + 0 * 3);
                    pp_vec3_normalize(mat + 1 * 3);
                    pp_vec3_normalize(mat + 2 * 3);
                }
            }
            return best;
        }
        if (node == endNode && quad == endQuad)
            return 0;
        d[0] = end[0] - cur[0];
        d[1] = end[1] - cur[1];
        d[2] = end[2] - cur[2];
        if (d[0] < 0.0f) {
            hit[0] = (f32)minx;
            t = (hit[0] - cur[0]) / d[0];
            hit[1] = d[1] * t + cur[1];
            hit[2] = d[2] * t + cur[2];
            if (hit[2] == (f32)(s32)minz && d[2] < 0.0f) {
                node = coll_quad_find(grid, grid_count, grid, (s16)(minx - 1), (s16)(minz - 1), &quad);
                moved = 1;
            } else if (hit[2] == (f32)(s32)maxz && d[2] < 0.0f) {
                node = coll_quad_find(grid, grid_count, grid, (s16)(minx - 1), (s16)(maxz - 1), &quad);
                moved = 1;
            } else if ((f32)(s32)minz <= hit[2] && hit[2] <= (f32)(s32)maxz) {
                node = coll_quad_find(grid, grid_count, grid, (s16)(minx - 1), (s16)pp_f2i_s32(ray_floor(hit[2])), &quad);
                moved = 1;
            }
        } else if (d[0] > 0.0f) {
            hit[0] = (f32)maxx;
            t = (hit[0] - cur[0]) / d[0];
            hit[1] = d[1] * t + cur[1];
            hit[2] = d[2] * t + cur[2];
            if (hit[2] == (f32)(s32)minz && d[2] < 0.0f) {
                node = coll_quad_find(grid, grid_count, grid, maxx, (s16)(minz - 1), &quad);
                moved = 1;
            } else if (hit[2] == (f32)(s32)maxz && d[2] < 0.0f) {
                node = coll_quad_find(grid, grid_count, grid, maxx, (s16)(maxz - 1), &quad);
                moved = 1;
            } else if ((f32)(s32)minz <= hit[2] && hit[2] <= (f32)(s32)maxz) {
                node = coll_quad_find(grid, grid_count, grid, maxx, (s16)pp_f2i_s32(ray_floor(hit[2])), &quad);
                moved = 1;
            }
        }
        if (!moved) {
            if (d[2] < 0.0f) {
                hit[2] = (f32)minz;
                t = (hit[2] - cur[2]) / d[2];
                hit[1] = d[1] * t + cur[1];
                hit[0] = d[0] * t + cur[0];
                if (hit[0] == (f32)(s32)minx && d[0] < 0.0f) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)(minx - 1), (s16)(minz - 1), &quad);
                } else if (hit[0] == (f32)(s32)maxx && d[0] < 0.0f) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)(maxx - 1), (s16)(minz - 1), &quad);
                } else if ((f32)(s32)minx <= hit[0] && hit[0] <= (f32)(s32)maxx) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)pp_f2i_s32(ray_floor(hit[0])), (s16)(minz - 1), &quad);
                }
            } else if (d[2] > 0.0f) {
                hit[2] = (f32)maxz;
                t = (hit[2] - cur[2]) / d[2];
                hit[1] = d[1] * t + cur[1];
                hit[0] = d[0] * t + cur[0];
                if (hit[0] == (f32)(s32)minx && d[0] < 0.0f) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)(minx - 1), maxz, &quad);
                } else if (hit[0] == (f32)(s32)maxx && d[0] < 0.0f) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)(maxx - 1), maxz, &quad);
                } else if ((f32)(s32)minx <= hit[0] && hit[0] <= (f32)(s32)maxx) {
                    node = coll_quad_find(grid, grid_count, grid, (s16)pp_f2i_s32(ray_floor(hit[0])), maxz, &quad);
                }
            }
        }
        cur[0] = hit[0];
        cur[1] = hit[1];
        cur[2] = hit[2];
        if (node == NULL)
            return 0;
    }
}

/* the ray on the loaded track with native vectors: the collision grid (the decoded table of the loaded road), the polygon table and the lists are
 * the road block's bytes */
u32 world_raycast_at(const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType)
{
    s32 gcount = coll_grid_count();
    const QNode *grid = coll_grid_nodes(g_grid_base, gcount);

    return world_raycast(grid, gcount, (const u8 *)g_polys, nt_poly_count(), g_polylists, start, end, mat, radius, snap, skipType);
}
