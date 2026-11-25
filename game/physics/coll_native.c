/*
 * coll_native -- the car-versus-track queries of the physics code on typed arguments: the collision grid, the polygon lists, the polygon test, the
 * tube and path refinements of the road. Each takes native values (a cell, a face, floats, arrays of the caller) and returns native results; the
 * callees (coll_quad_find, trk_polylist_decode, trk_vidx_decode, trk_poly_test, trk_road_tube, fPathInterp) are called directly.
 *
 * The road's collision data is loader-owned bytes the model has no typed members for (g_grid_base, g_polylists, g_vidx and the segment table g_segs
 * are plain words holding the data's address; see contact_native.h): this file is the one place that reads them, as the typed views the callees
 * take (QNode grid, RoadSegV segments, the polygon list and vertex index streams). The faces (CollPoly) and the vertex table (CollVert) are typed
 * records.
 *
 * A grid cell is named by the address of its node (the word the car keeps for each wheel); coll_cell_find turns it into the node of a gathered grid
 * and back.
 *
 * ROM: none (C helper)
 */
#include "native/nat_track_b5.h"
#include "physics/contact_native.h"

const QNode *coll_quad_find(const QNode *grid, s32 grid_count, const QNode *n, s16 x, s16 y, s16 *out);
void trk_polylist_decode(const u8 *input, s32 count, u16 *front, u32 marker);
s32 trk_vidx_decode(const u8 *input, s32 n, s16 *out);
s16 trk_poly_test(const CollPoly *poly, const VertV *verts, s32 vert_count, const u8 *vidx, const f32 wp[3], const f32 *q, f32 pt[3],
                  f32 *bound, s16 *outIdx, f32 mat[9], f32 zmin);
void trk_road_tube(const RoadSegV *segs, s32 count, u16 idx, const f32 position[3], f32 outPosition[3], f32 outMatrix[9], f32 threshold);
void fPathInterp(const RoadSegV *segs, s32 count, s32 flag, u16 idx, const f32 pos[3], f32 outPos[3], f32 outMat[9]);

#define LIST_SLACK 16            /* the decode of an inconsistent run writes this far outside its list */
#define LIST_MAX 255             /* a polygon list has at most 255 entries (its count is a byte) */
#define INDEX_STREAM_PAD 16      /* bytes of the vertex index stream read past the polygon's own */
#define DECODED_MAX (15 + 32)    /* the decoded vertex indices of one polygon (15) and the run the decode may write after them */

/* The road's collision grid and segment table are read-only while a road is loaded: each is gathered into its typed view once per road and kept
 * (road_tables_init starts a new road: coll_road_loaded). A query reads the kept view; a different table address gathers it again. */
static u32 road_serial = 1;
static struct { u32 serial; u32 base; QNode *nodes; } grid_view;
static struct { u32 serial; u32 table; s32 count; RoadSegV *segs; } segment_view;

void coll_road_loaded(void)
{
    road_serial++;
}

const QNode *coll_grid_view(u32 base)
{
    if (grid_view.nodes == NULL || grid_view.serial != road_serial || grid_view.base != base) {
        free(grid_view.nodes);
        grid_view.nodes = nt_get_grid(base, QGRID_MAX);     /* trk_grid_descend follows child indices over the whole table */
        grid_view.serial = road_serial;
        grid_view.base = base;
    }
    return grid_view.nodes;
}

const RoadSegV *coll_segments_view(u32 table, s32 count)
{
    if (segment_view.segs == NULL || segment_view.serial != road_serial || segment_view.table != table || segment_view.count != count) {
        free(segment_view.segs);
        segment_view.segs = nt_get_segs(table, count);
        segment_view.serial = road_serial;
        segment_view.table = table;
        segment_view.count = count;
    }
    return segment_view.segs;
}

/* the grid node at (x, y) starting from `cell` (0: the root), and the slot of the node's quadrant; 0 when nothing holds the point. The cell is the node's address. */
u32 coll_cell_find(u32 cell, s16 x, s16 y, s16 *slot)
{
    u32 base = g_grid_base != 0 ? g_grid_base : cell;   /* the root word is read when the call starts at the root or follows a sibling link */
    s32 count = nt_grid_count();
    const QNode *grid = coll_grid_view(base);
    s16 quadrant = *slot;
    const QNode *start = cell != 0 ? &grid[nat_idx((s32)((cell - base) / 20u), (u32)count)] : NULL;
    const QNode *found = coll_quad_find(grid, count, start, x, y, &quadrant);
    u32 result = found ? base + 20u * (u32)(found - grid) : 0;

    if (found)
        *slot = quadrant;
    return result;
}

/* the face indices of the polygon list at `src` (its `n` run-length words), written to out[0 .. n) */
void coll_list_decode(u32 src, s32 n, u16 *out, u32 marker)
{
    u16 buffer[LIST_MAX + 2 * LIST_SLACK];
    u8 stream[2 * LIST_MAX + 16];
    s32 k;

    if (n <= 0 || n > LIST_MAX)
        return;
    memset(buffer, 0, sizeof buffer);
    nt_get(src, stream, (u32)n * 2u + 16u);
    trk_polylist_decode(stream, n, buffer + LIST_SLACK, marker);
    for (k = 0; k < n; k++)
        out[k] = buffer[LIST_SLACK + k];
}

/* the vertex indices of a face: index[0 .. cnt) from its stream in the road's index data; returns the vertex count of the stream */
s32 coll_vertex_indices(const CollPoly *face, u16 *index)
{
    u8 stream[15 * 3 + INDEX_STREAM_PAD];
    s16 decoded[DECODED_MAX];
    u32 names = (u32)(face->cnt & 15);
    s32 count;
    u32 k;

    nt_get(g_vidx + (u32)(u16)face->off, stream, names * 3u + INDEX_STREAM_PAD);
    memset(decoded, 0, sizeof decoded);
    count = trk_vidx_decode(stream, (s32)names, decoded);
    for (k = 0; k < names; k++)
        index[k] = (u16)decoded[k];
    return count;
}

/* the polygon test of a wheel (or of a wheel's last position, `last` non-NULL) against a face: the nearest point, the depth, the edge and the face basis */
s16 coll_poly_test(const CollPoly *face, const f32 wp[3], const f32 *last, f32 point[3], f32 *depth, s16 *vertex, f32 basis[9], f32 limit)
{
    u32 names = (u32)(face->cnt & 15);
    u8 stream[15 * 3 + INDEX_STREAM_PAD];
    s16 decoded[DECODED_MAX];
    VertV *verts;
    s32 vert_count = 1;
    s16 result;
    u32 k;

    nt_get(g_vidx + (u32)(u16)face->off, stream, names * 3u + INDEX_STREAM_PAD);
    memset(decoded, 0, sizeof decoded);
    trk_vidx_decode(stream, (s32)names, decoded);
    for (k = 0; k < names; k++) {
        if ((s32)(u16)decoded[k] + 1 > vert_count)
            vert_count = (s32)(u16)decoded[k] + 1;
    }
    verts = (VertV *)calloc((size_t)vert_count, sizeof *verts);       /* only the vertices the face names are filled in */
    for (k = 0; k < names; k++) {
        const CollVert *v = coll_vert((u16)decoded[k]);

        verts[(u16)decoded[k]].x = v->pos[0];
        verts[(u16)decoded[k]].y = v->pos[1];
        verts[(u16)decoded[k]].z = v->pos[2];
        verts[(u16)decoded[k]].w = v->frac;
    }
    result = trk_poly_test(face, verts, vert_count, stream, wp, last, point, depth, vertex, basis, limit);
    free(verts);
    return result;
}

/* the road segments of the loaded road (the header word of the road names their count) */
static const RoadSegV *road_segments(s32 *count)
{
    u32 header = chase_cam_target ? nat_map_n64(chase_cam_target) : 0;

    *count = (s32)nt_get_u16(header);
    return coll_segments_view(g_segs.table_addr, *count);
}

/* the point and basis of a tube road segment (the face's wall) at `position`: `point` and `basis` are the callee's outputs */
void coll_road_tube(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9], f32 limit)
{
    s32 count;
    const RoadSegV *segs = road_segments(&count);

    trk_road_tube(segs, count, vertex, position, point, basis, limit);
}

/* the point and basis of a smooth road segment (the face's path) at `position` */
void coll_path_interp(u16 vertex, const f32 position[3], f32 point[3], f32 basis[9])
{
    s32 count;
    const RoadSegV *segs = road_segments(&count);

    fPathInterp(segs, count, 0, vertex, position, point, basis);
}
