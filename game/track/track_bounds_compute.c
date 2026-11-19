/*
 * track_bounds_compute — computes the bounding box of the track vertices.
 *
 * Sets the minimum (s16 x, y, z) to 32767 and the maximum to -32767, then folds
 * in every vertex of the track's vertex array that is eligible: its index is
 * below the vertex selection's primary count (map_net), or it lies in one of the
 * road descriptors' point ranges whose kind is 1. A descriptor's range is
 * `count` vertices from its `points` word, which names a place in the vertex
 * array: the typed parameter holds it as the first vertex index and the count.
 *
 * The vertex array, the ranges and the two bounds are typed parameters (the registry thunk gathers
 * them from the loaded track and writes the bounds back to the state).
 *
 * ROM: 0x800B9740 (408 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
#include "native/nat_track_u6.h"

void track_bounds_compute(const RoadPointV *vertices, s32 vertex_count, const VertexRangeV *ranges, s32 range_count, s16 bounds_min[3], s16 bounds_max[3]);

void track_bounds_compute(const RoadPointV *vertices, s32 vertex_count, const VertexRangeV *ranges, s32 range_count, s16 bounds_min[3], s16 bounds_max[3])
{
    s32 i, j, axis;

    for (axis = 0; axis < 3; axis++) {
        bounds_min[nat_idx(axis, 3)] = 32767;
        bounds_max[nat_idx(axis, 3)] = -32767;
    }
    for (i = 0; i < vertex_count; i++) {
        s32 eligible;
        s16 v[3];

        if (i < map_net) {
            eligible = 1;
        } else {
            eligible = 0;
            for (j = 0; j < range_count; j++) {
                const VertexRangeV *rg = &ranges[nat_idx(j, (u32)range_count)];

                if (i >= rg->first && i < rg->first + rg->count && rg->kind == 1)
                    eligible = 1;
            }
        }
        if (eligible != 1)
            continue;
        v[0] = vertices[i].x;
        v[1] = vertices[i].y;
        v[2] = vertices[i].z;
        for (axis = 0; axis < 3; axis++) {
            s16 *lo = &bounds_min[nat_idx(axis, 3)], *hi = &bounds_max[nat_idx(axis, 3)];

            *lo = *lo < v[axis] ? *lo : v[axis];
            *hi = v[axis] < *hi ? *hi : v[axis];
        }
    }
}

PPRet pp_thunk_track_bounds_compute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 vertex_count = (s32)track_801527A4.vertex_count;
        u32 vbase = nat_map_n64(unk_801409E8.unk_0);
        RoadPointV *vertices = nt_get_points(vbase, vertex_count);
        s32 range_count = (s32)road_graph.branch_count;
        VertexRangeV *ranges = nt_vertex_ranges_gather(nat_map_n64(road_graph.branches), range_count, vbase);
        s16 bounds_min[3], bounds_max[3];

        track_bounds_compute(vertices, vertex_count, ranges, range_count, bounds_min, bounds_max);
        nt_put_s16(0x801407D4u, bounds_min[0]);
        nt_put_s16(0x801407D6u, bounds_min[1]);
        nt_put_s16(0x801407D8u, bounds_min[2]);
        nt_put_s16(0x801407B4u, bounds_max[0]);
        nt_put_s16(0x801407B6u, bounds_max[1]);
        nt_put_s16(0x801407B8u, bounds_max[2]);
        free(vertices);
        free(ranges);
    }
    return r;
}
const PPPortInfo pp_info_track_bounds_compute = { "track_bounds_compute", 0x800B9740u, "", 'v', 32, pp_thunk_track_bounds_compute, 'g' };
