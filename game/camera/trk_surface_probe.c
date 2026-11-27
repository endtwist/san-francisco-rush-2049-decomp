/*
 * trk_surface_probe — looks up the road surface under a position.
 *
 * Takes a position, an output vector and a matrix. It finds the grid cell (g_grid_base), decodes the polygon list (trk_polylist_decode into g_polys),
 * tests candidates with trk_poly_test and handles tube and smooth road segments through trk_road_tube and fPathInterp, normalising results with
 * vec3_normalize. Returns the polygon found.
 *
 * The position, the output vector and the matrix are typed float pointers. The grid descent, the polygon list decode, the polygon test and the tube
 * and path refinements are the typed queries of physics/coll_native.c; the quadrant, the decoded face indices, the hit point, the depth, the vertex
 * and the face basis are locals of the probe. The polygon found is a CollPoly (trk_surface_probe_poly). The four position tries are a loop; the
 * position is moved by the same adds and subtracts in the same order.
 *
 * ROM: 0x800C4200 (1232 bytes)  trk_surface_probe_poly
 */
#include "native/types.h"
#include "physics/contact_native.h"

#define SURFACE_RANGE 2.5e2f          /* the search depth: a face deeper than this (in abs) is not a hit */
#define SURFACE_ZMIN (-20.0f)        /* the polygon test's lower bound of the face height */
#define TUBE_FLOOR (-5.0f)            /* a tube hit below this is not a surface */
#define POLY_TYPE_TUBE 0x2000         /* CollPoly.type bits: a tube road segment, a smooth (path) road segment */
#define POLY_TYPE_PATH 0x1000
#define LIST_ENTRIES 255              /* a polygon list has at most 255 entries (its count is a byte) */

f32 pp_vec3_normalize(f32 *v);   /* math/vec3_normalize.c */

/* one lookup at the current position: the polygon (and the hit point in out, the road matrix in mat), or NULL */
static const CollPoly *probe_once(const f32 pos[3], f32 out[3], f32 mat[9])
{
    const CollPoly *best = NULL;
    u16 ids[LIST_ENTRIES + 1];
    u16 best_vertex = 0;
    s16 quadrant = 0;
    f32 best_abs;
    f32 best_h;
    f32 pt[3];
    f32 hit[3];
    f32 basis[9];
    const u8 *node;
    u32 off;
    const u8 *list_at;
    s32 n;
    s32 i;

    node = coll_cell_find(g_grid_base, (s16)pp_f2i_s32(coll_floor(pos[0])), (s16)pp_f2i_s32(coll_floor(pos[2])), &quadrant);
    if (node == NULL)
        return NULL;
    off = (u32)((node[12 + 2 * (quadrant & 3)] << 8) | node[13 + 2 * (quadrant & 3)]);   /* the quadrant's list offset (big-endian halfword at +12) */
    if (node[3] & (16u << (quadrant & 31)))
        off = off | 65536;
    if (off == 0)
        return NULL;
    list_at = g_polylists + off;
    n = (s32)list_at[0];
    best_h = SURFACE_RANGE;
    best_abs = SURFACE_RANGE;
    coll_list_decode(list_at + 1, n, ids, 0xFFFFFFFFu);
    for (i = 0; i < n; i++) {
        const CollPoly *poly = coll_face(ids[i]);
        f32 bound = best_abs;
        s16 vertex = 0;

        if ((poly->type & 15) == 5 || (poly->type & 15) == 6 || (poly->type & 15) == 15)
            continue;
        if (coll_poly_test(poly, pos, NULL, hit, &bound, &vertex, basis, SURFACE_ZMIN) != 0) {
            if (fabsf(bound) < best_abs) {
                best = poly;
                best_vertex = (u16)vertex;
                best_abs = fabsf(bound);
                best_h = bound;
                out[0] = hit[0];
                out[1] = hit[1];
                out[2] = hit[2];
                memcpy(mat, basis, sizeof basis);
            }
        }
    }
    if (best_abs == SURFACE_RANGE)
        return NULL;
    if (best->type & POLY_TYPE_TUBE) {
        coll_road_tube(best_vertex, pos, out, mat, SURFACE_RANGE);
        if (out[1] < TUBE_FLOOR)
            return NULL;
        pt[0] = mat[1 * 3 + 0] * -out[1];
        pt[1] = mat[1 * 3 + 1] * -out[1];
        pt[2] = mat[1 * 3 + 2] * -out[1];
    } else {
        if (best->type & POLY_TYPE_PATH) {
            coll_path_interp(best_vertex, pos, out, mat);
            pp_vec3_normalize(&mat[0 * 3]);
            pp_vec3_normalize(&mat[1 * 3]);
            pp_vec3_normalize(&mat[2 * 3]);
        }
        pt[0] = mat[1 * 3 + 0] * -best_h;
        pt[1] = mat[1 * 3 + 1] * -best_h;
        pt[2] = mat[1 * 3 + 2] * -best_h;
    }
    out[0] = pos[0] + pt[0];
    out[1] = pos[1] + pt[1];
    out[2] = pos[2] + pt[2];
    return best;
}

/* The road polygon under the position (the position is moved by the four tries), the hit point (3 floats) and the road
 * matrix (9 floats); NULL when no polygon is under any of the tries */
const CollPoly *trk_surface_probe_poly(f32 pos[3], f32 out[3], f32 mat[9])
{
    s32 tries;

    for (tries = 0; tries < 4; tries++) {
        const CollPoly *poly;

        if (tries == 1) {
            pos[0] = pos[0] + 1.0f;
        } else if (tries == 2) {
            pos[0] = pos[0] - 1.0f;
            pos[2] = pos[2] + 1.0f;
        } else if (tries == 3) {
            pos[2] = pos[2] - 2.0f;
        }
        poly = probe_once(pos, out, mat);
        if (poly != NULL)
            return poly;
    }
    return NULL;
}
