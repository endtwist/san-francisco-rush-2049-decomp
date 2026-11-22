/*
 * trk_surface_probe — looks up the road surface under a position.
 *
 * Takes a position, an output vector and a matrix. It finds the grid cell
 * (0x800ACA9C, grid at 0x80124EEC), decodes the polygon list (trk_polylist_decode
 * into the polygons at 0x801497F8), tests candidates with trk_poly_test and
 * handles tube and smooth road segments through trk_road_tube and fPathInterp,
 * normalising results with vec3_normalize. Returns the polygon or segment
 * found.
 *
 * ROM: 0x800C4200 (1232 bytes)
 *
 * Native: the position, the output vector and the frame are typed float pointers (the thunk loads the words and stores them back; they are
 * registered at their addresses so the callees that still take N64 addresses see them). The collision grid, the polygon table and the polygon
 * lists are typed parameters the thunk gathers (a node of the grid and a polygon are handles: base address plus index). The locals the callees
 * fill (index list, point, height, quarter, index, matrix) live where the callees are told to write them, in the original's frame
 * (nt_frame_base, +172 list, +244 point, +264 height, +274 quarter, +278 index, +284 matrix); a result is read back from there. A node, polygon or
 * list index outside its table is a fault. The four position tries are a loop; the position is moved by the same adds and subtracts in the same order.
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_u5.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

#undef trk_surface_probe /* rom_calls.h: the registry call macro of this function */


u32 trk_surface_probe(const QNode *grid, s32 grid_count, u32 grid_base, const CollPoly *polys, s32 poly_count, u32 polys_base,
                      const u8 *lists, f32 pos[3], f32 out[3], f32 mat[9]);

static f32 probe_floor(f32 v)
{
    if (v < 0.0f && (f32)pp_f2i_s32(v) != v)
        return v - 1.0f;
    return v;
}

/* one lookup at the current position; the polygon address, or 0 */
static u32 probe_once(const QNode *grid, s32 grid_count, u32 grid_base, const CollPoly *polys, s32 poly_count, u32 polys_base,
                      const u8 *lists, f32 pos[3], f32 out[3], f32 mat[9])
{
    u32 fp = nt_frame_base(320);
    u32 pos_n = nat_map_n64(pos), out_n = nat_map_n64(out), mat_n = nat_map_n64(mat);
    u32 node;
    u32 off;
    u32 best = 0;
    const CollPoly *bestp = NULL;
    u16 bestIdx = 0;
    f32 bestAbs;
    f32 bestH;
    f32 x, z;
    f32 pt[3];
    s32 n;
    s32 i;
    u32 list_at;

    x = probe_floor(pos[0]);
    z = probe_floor(pos[2]);
    node = coll_quad_find(g_grid_base, (s16)pp_f2i_s32(x), (s16)pp_f2i_s32(z), fp + 274);
    if (node == 0)
        return 0;
    {
        const QNode *q = &grid[nat_idx((s32)((node - grid_base) / 20u), (u32)grid_count)];
        s16 quad = (s16)nt_ld_u16(fp + 274);

        off = q->child[nat_idx((s32)quad, 4)];
        if (q->mask & (16 << (quad & 31)))
            off = off | 65536;
    }
    if (off == 0)
        return 0;
    list_at = g_polylists + off;
    n = lists[nat_idx((s32)off, U5_LIST_BYTES)];
    bestH = (f32)250;
    bestAbs = 2.5e2f;
    trk_polylist_decode(list_at + 1, n, fp + 172, -1);
    for (i = 0; i < n; i++) {
        u32 idx = nt_ld_u16(fp + 172 + (u32)i * 2u);
        const CollPoly *poly = &polys[nat_idx((s32)idx, (u32)poly_count)];
        u32 poly_n = polys_base + idx * 24u;

        if ((poly->type & 15) == 5 || (poly->type & 15) == 6 || (poly->type & 15) == 15)
            continue;
        nat_st_f32(fp + 264, bestAbs);
        if ((s16)trk_poly_test(poly_n, pos_n, 0, fp + 244, fp + 264, fp + 278, fp + 284, -2.0e1f) != 0) {
            f32 h = nat_ld_f32(fp + 264);

            if (fabsf(h) < bestAbs) {
                best = poly_n;
                bestp = poly;
                bestIdx = nt_ld_u16(fp + 278);
                bestAbs = fabsf(h);
                bestH = h;
                out[0] = nat_ld_f32(fp + 244 + 0 * 4u);
                out[1] = nat_ld_f32(fp + 244 + 1 * 4u);
                out[2] = nat_ld_f32(fp + 244 + 2 * 4u);
                mat3_copy(fp + 284, mat_n);
                nt_reload_f32(mat, 9);
            }
        }
    }
    if (bestAbs == 2.5e2f)
        return 0;
    if (bestp->type & 8192) {
        trk_road_tube(best, bestIdx, pos_n, out_n, mat_n, 2.5e2f);
        nt_reload_f32(out, 3);
        nt_reload_f32(mat, 9);
        if (out[1] < -5.0f)
            return 0;
        pt[0] = mat[1 * 3 + 0] * -out[1];
        pt[1] = mat[1 * 3 + 1] * -out[1];
        pt[2] = mat[1 * 3 + 2] * -out[1];
    } else {
        if (bestp->type & 4096) {
            fPathInterp(best, bestIdx, pos_n, out_n, mat_n);
            nt_reload_f32(out, 3);
            nt_reload_f32(mat, 9);
            vec3_normalize(mat_n + 0 * 12u);
            vec3_normalize(mat_n + 1 * 12u);
            vec3_normalize(mat_n + 2 * 12u);
            nt_reload_f32(mat, 9);
        }
        pt[0] = mat[1 * 3 + 0] * -bestH;
        pt[1] = mat[1 * 3 + 1] * -bestH;
        pt[2] = mat[1 * 3 + 2] * -bestH;
    }
    out[0] = pos[0] + pt[0];
    out[1] = pos[1] + pt[1];
    out[2] = pos[2] + pt[2];
    return best;
}

u32 trk_surface_probe(const QNode *grid, s32 grid_count, u32 grid_base, const CollPoly *polys, s32 poly_count, u32 polys_base,
                      const u8 *lists, f32 pos[3], f32 out[3], f32 mat[9])
{
    s32 tries;

    for (tries = 0; tries < 4; tries++) {
        u32 r;

        if (tries == 1) {
            pos[0] = pos[0] + 1.0f;
        } else if (tries == 2) {
            pos[0] = pos[0] - 1.0f;
            pos[2] = pos[2] + 1.0f;
        } else if (tries == 3) {
            pos[2] = pos[2] - 2.0f;
        }
        r = probe_once(grid, grid_count, grid_base, polys, poly_count, polys_base, lists, pos, out, mat);
        if (r != 0)
            return r;
    }
    return 0;
}

/* The probe on the loaded track: gathers the grid, the polygon table and the lists, runs the four tries. `pos`, `out` and `mat` must be mapped
 * (registered at an address) by the caller: the callees that take N64 addresses name them. */
static u32 trk_surface_probe_gathered(f32 pos[3], f32 out[3], f32 mat[9])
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
    hit = trk_surface_probe(grid, gcount, gbase, polys, pcount, pbase, lists, pos, out, mat);
    free(grid);
    free(polys);
    free(lists);
    return hit;
}

/* trk_surface_probe on native vectors: the probe position (moved by the four tries), the hit point (3 floats) and the road matrix (9 floats).
 * Returns the polygon's handle, or 0. */
s32 trk_surface_probe_at(f32 pos[3], f32 out[3], f32 mat[9])
{
    u32 hit;

    nat_local_addr(pos, 3 * sizeof(f32));
    nat_local_addr(out, 3 * sizeof(f32));
    nat_local_addr(mat, 9 * sizeof(f32));
    hit = trk_surface_probe_gathered(pos, out, mat);
    nat_local_release(pos);
    nat_local_release(out);
    nat_local_release(mat);
    return (s32)hit;
}

PPRet pp_thunk_trk_surface_probe(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    {
        u32 pos_n = a[0].v.i, out_n = a[1].v.i, mat_n = a[2].v.i;
        f32 pos[3], out[3], mat[9];
        nat_ld_f32v(pos_n, pos, 3);
        nat_ld_f32v(out_n, out, 3);
        nat_ld_f32v(mat_n, mat, 9);
        nat_foreign_add(pos_n, sizeof pos, pos, sizeof pos, 0, 0, "pos");
        nat_foreign_add(out_n, sizeof out, out, sizeof out, 0, 0, "out");
        nat_foreign_add(mat_n, sizeof mat, mat, sizeof mat, 0, 0, "mat");
        r.i = trk_surface_probe_gathered(pos, out, mat);
        nat_foreign_remove(pos);
        nat_foreign_remove(out);
        nat_foreign_remove(mat);
        nat_st_f32v(pos_n, pos, 3);
        nat_st_f32v(out_n, out, 3);
        nat_st_f32v(mat_n, mat, 9);
    }
    return r;
}
const PPPortInfo pp_info_trk_surface_probe = { "trk_surface_probe", 0x800C4200u, "iii", 'i', 32, pp_thunk_trk_surface_probe, 'g' };
