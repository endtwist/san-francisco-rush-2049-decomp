/*
 * world_raycast — ground and wall ray query against the collision quadtree.
 *
 * Takes a start and an end point, a result matrix, a radius, a snap flag and a
 * polygon type to skip. It finds the grid cell with coll_quad_find, decodes the
 * polygon lists (trk_polylist_decode), tests the candidate polygons and uses
 * fPathInterp and trk_road_tube for road segments and tubes. Returns non-zero
 * when the ray hits something.
 *
 * ROM: 0x800ADD58 (3580 bytes)
 *
 * Native: the start and end points and the result matrix are typed float pointers (the thunk loads the words and stores them back, registered
 * at their addresses for the callees that still take N64 addresses); the grid, the polygon table and the polygon lists are typed parameters the
 * thunk gathers (a node or a polygon is a handle: base address plus index; an index outside its table is a fault). The current point, the step
 * and the hit point are native locals; what the callees fill or read (current point +44, quarters +36 / +40, hit +68, road output +80, polygon
 * index +92, list +96, matrix +0 of the original's 168-byte frame) is exchanged through nt_frame_base.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_u5.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

#undef world_raycast /* rom_calls.h: the registry call macro of this function */


u32 world_raycast(const QNode *grid, s32 grid_count, u32 grid_base, const CollPoly *polys, s32 poly_count, u32 polys_base, const u8 *lists,
                  const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType);

static f32 ray_floor(f32 v)
{
    if (v < 0.0f && (f32)pp_f2i_s32(v) != v)
        return v - 1.0f;
    return v;
}

static void ray_find(u32 fp, s16 x, s16 y, u32 *node)
{
    *node = coll_quad_find(g_grid_base, x, y, fp + 36);
}

u32 world_raycast(const QNode *grid, s32 grid_count, u32 grid_base, const CollPoly *polys, s32 poly_count, u32 polys_base, const u8 *lists,
                  const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType)
{
    u32 fp = nt_frame_base(168);
    u32 end_n = nat_map_n64(end), mat_n = nat_map_n64(mat);
    u32 best = 0;
    const CollPoly *bestp = NULL;
    u16 bestIdx = 0;
    u32 node, endNode;
    f32 cur[3], d[3], hit[3];
    f32 t;
    s16 minx, maxx, minz, maxz, mx, mz;
    s32 i;

    cur[0] = start[0];
    cur[1] = start[1];
    cur[2] = start[2];
    nat_st_f32v(fp + 44, cur, 3);
    nat_ld_f32v(fp + 68, hit, 3);
    node = coll_quad_find(g_grid_base, (s16)pp_f2i_s32(ray_floor(cur[0])), (s16)pp_f2i_s32(ray_floor(cur[2])), fp + 36);
    if (node == 0)
        return 0;
    endNode = coll_quad_find(g_grid_base, (s16)pp_f2i_s32(ray_floor(end[0])), (s16)pp_f2i_s32(ray_floor(end[2])), fp + 40);
    for (;;) {
        const QNode *q = &grid[nat_idx((s32)((node - grid_base) / 20u), (u32)grid_count)];
        s16 quad = (s16)nt_ld_u16(fp + 36);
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

            trk_polylist_decode(g_polylists + off + 1, n, fp + 96, -1);
            for (i = 0; i < n; i++) {
                u32 idx = nt_ld_u16(fp + 96 + (u32)i * 2u);
                const CollPoly *poly = &polys[nat_idx((s32)idx, (u32)poly_count)];
                u32 poly_n = polys_base + idx * 24u;

                if ((poly->type & 15) == 15 || (poly->type & 15) == skipType)
                    continue;
                if ((s16)trk_poly_segment_test(fp + 44, end_n, fp + 68, poly_n, fp + 92, 0, fp + 80, fp + 0, radius * radius) != 0) {
                    nat_ld_f32v(fp + 68, hit, 3);
                    if (hit[0] < (f32)(s32)minx || (f32)(s32)maxx <= hit[0] || hit[2] < (f32)(s32)minz || (f32)(s32)maxz <= hit[2])
                        continue;
                    end[0] = hit[0];
                    end[1] = hit[1];
                    end[2] = hit[2];
                    if (nat_is_frame_word(end_n))
                        nat_st_f32v(end_n, end, 3); /* a frame word has no host object behind it: the callee reads the cell */
                    mat3_copy(fp + 0, mat_n);
                    nt_reload_f32(mat, 9);
                    best = poly_n;
                    bestp = poly;
                    bestIdx = nt_ld_u16(fp + 92);
                } else {
                    nat_ld_f32v(fp + 68, hit, 3);
                }
            }
        }
        if (best != 0) {
            if (snap != 0) {
                if (bestp->type & 8192) {
                    trk_road_tube(best, bestIdx, end_n, fp + 80, mat_n, 2.5e2f);
                    nt_reload_f32(mat, 9);
                } else if (bestp->type & 4096) {
                    fPathInterp(best, bestIdx, end_n, fp + 80, mat_n);
                    nt_reload_f32(mat, 9);
                    vec3_normalize(mat_n + 0 * 12u);
                    vec3_normalize(mat_n + 1 * 12u);
                    vec3_normalize(mat_n + 2 * 12u);
                    nt_reload_f32(mat, 9);
                }
            }
            return best;
        }
        if (node == endNode && quad == (s16)nt_ld_u16(fp + 40))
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
                ray_find(fp, (s16)(minx - 1), (s16)(minz - 1), &node);
                moved = 1;
            } else if (hit[2] == (f32)(s32)maxz && d[2] < 0.0f) {
                ray_find(fp, (s16)(minx - 1), (s16)(maxz - 1), &node);
                moved = 1;
            } else if ((f32)(s32)minz <= hit[2] && hit[2] <= (f32)(s32)maxz) {
                ray_find(fp, (s16)(minx - 1), (s16)pp_f2i_s32(ray_floor(hit[2])), &node);
                moved = 1;
            }
        } else if (d[0] > 0.0f) {
            hit[0] = (f32)maxx;
            t = (hit[0] - cur[0]) / d[0];
            hit[1] = d[1] * t + cur[1];
            hit[2] = d[2] * t + cur[2];
            if (hit[2] == (f32)(s32)minz && d[2] < 0.0f) {
                ray_find(fp, maxx, (s16)(minz - 1), &node);
                moved = 1;
            } else if (hit[2] == (f32)(s32)maxz && d[2] < 0.0f) {
                ray_find(fp, maxx, (s16)(maxz - 1), &node);
                moved = 1;
            } else if ((f32)(s32)minz <= hit[2] && hit[2] <= (f32)(s32)maxz) {
                ray_find(fp, maxx, (s16)pp_f2i_s32(ray_floor(hit[2])), &node);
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
                    ray_find(fp, (s16)(minx - 1), (s16)(minz - 1), &node);
                } else if (hit[0] == (f32)(s32)maxx && d[0] < 0.0f) {
                    ray_find(fp, (s16)(maxx - 1), (s16)(minz - 1), &node);
                } else if ((f32)(s32)minx <= hit[0] && hit[0] <= (f32)(s32)maxx) {
                    ray_find(fp, (s16)pp_f2i_s32(ray_floor(hit[0])), (s16)(minz - 1), &node);
                }
            } else if (d[2] > 0.0f) {
                hit[2] = (f32)maxz;
                t = (hit[2] - cur[2]) / d[2];
                hit[1] = d[1] * t + cur[1];
                hit[0] = d[0] * t + cur[0];
                if (hit[0] == (f32)(s32)minx && d[0] < 0.0f) {
                    ray_find(fp, (s16)(minx - 1), maxz, &node);
                } else if (hit[0] == (f32)(s32)maxx && d[0] < 0.0f) {
                    ray_find(fp, (s16)(maxx - 1), maxz, &node);
                } else if ((f32)(s32)minx <= hit[0] && hit[0] <= (f32)(s32)maxx) {
                    ray_find(fp, (s16)pp_f2i_s32(ray_floor(hit[0])), maxz, &node);
                }
            }
        }
        cur[0] = hit[0];
        cur[1] = hit[1];
        cur[2] = hit[2];
        nat_st_f32v(fp + 44, cur, 3);
        nat_st_f32v(fp + 68, hit, 3);
        if (node == 0)
            return 0;
    }
}

/* the ray on the loaded track with native vectors: the collision grid, the polygon table and the lists are gathered as typed views; `end` and
 * `mat` are mapped for the callees that name them by address for the length of the call */
u32 world_raycast_at(const f32 start[3], f32 end[3], f32 mat[9], f32 radius, s32 snap, s32 skipType)
{
    u32 gbase = g_grid_base;
    s32 gcount = nt_grid_count();
    QNode *grid = nt_get_grid(gbase, gcount);
    u32 pbase = g_polys ? nat_map_n64(g_polys) : 0;
    s32 pcount = nt_poly_count();
    CollPoly *polys = nt_get_polys(pbase, pcount);
    u8 *lists = (u8 *)calloc(U5_LIST_BYTES, 1);
    u32 hit;

    nt_get_fast(g_polylists, lists, U5_LIST_BYTES);
    nat_local_addr(end, 3 * sizeof(f32));
    nat_local_addr(mat, 9 * sizeof(f32));
    hit = world_raycast(grid, gcount, gbase, polys, pcount, pbase, lists, start, end, mat, radius, snap, skipType);
    nat_local_release(end);
    nat_local_release(mat);
    free(grid);
    free(polys);
    free(lists);
    return hit;
}

PPRet pp_thunk_world_raycast(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 start_n = a[0].v.i, end_n = a[1].v.i, mat_n = a[2].v.i;
        u32 gbase = g_grid_base;
        s32 gcount = nt_grid_count();
        QNode *grid = nt_get_grid(gbase, gcount);
        u32 pbase = g_polys ? nat_map_n64(g_polys) : 0;
        s32 pcount = nt_poly_count();
        CollPoly *polys = nt_get_polys(pbase, pcount);
        u8 *lists = (u8 *)calloc(U5_LIST_BYTES, 1);
        f32 start[3], end[3], mat[9];
        nt_get_fast(g_polylists, lists, U5_LIST_BYTES);
        nat_ld_f32v(start_n, start, 3);
        nat_ld_f32v(end_n, end, 3);
        nat_ld_f32v(mat_n, mat, 9);
        nat_foreign_add(end_n, sizeof end, end, sizeof end, 0, 0, "end");
        nat_foreign_add(mat_n, sizeof mat, mat, sizeof mat, 0, 0, "mat");
        r.i = world_raycast(grid, gcount, gbase, polys, pcount, pbase, lists, start, end, mat, a[3].v.f, (s32)a[4].v.i, (s32)a[5].v.i);
        nat_foreign_remove(end);
        nat_foreign_remove(mat);
        nat_st_f32v(end_n, end, 3);
        nat_st_f32v(mat_n, mat, 9);
        free(grid);
        free(polys);
        free(lists);
    }
    return r;
}
const PPPortInfo pp_info_world_raycast = { "world_raycast", 0x800ADD58u, "iiifii", 'i', 32, pp_thunk_world_raycast, 'g' };
