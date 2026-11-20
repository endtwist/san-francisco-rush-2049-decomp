/*
 * gate_node_cross_find — finds where a route's points switch side of a section.
 *
 * Arguments: a section of cp_hdr (80-byte record: position x/z at +12/+20,
 * direction dx/dz at +24/+32, squared range at +36) and a route index. Returns
 * -1 if the route index is not below the count of map_net (0x801407F0). A route
 * record (16 bytes) of type 2 yields 0 for section 0 and -1 otherwise. For
 * other routes it walks the route's 6-byte points: among the points within the
 * squared range of the section it takes the side of each (sign of the dot
 * product with the direction) and returns the index of the first in-range point
 * whose side differs from the first in-range point's, or -1 if none does.
 *
 * ROM: 0x800BA46C (432 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_road_table.h"
#include <assert.h>

s32 pp_gate_node_cross_find(s16 who, s16 route);

/* The branch records and their points are heap records behind pointers, not arrays of the native state: element i is made at its N64
 * address (16-byte branches, 6-byte points). */
static RoadBranch *road_branch_at(s32 index)
{
    return &road_graph.branches->b[nat_idx(index, 1916)];
}

static RoadPoint *road_point_at(const RoadBranch *branch, s32 index)
{
    return (RoadPoint *)nat_obj_at(NAT_SID_RoadPoint, nat_map_n64(branch->pts) + (u32)index * 6u);
}

s32 pp_gate_node_cross_find(s16 who, s16 route)
{
    s16 i;
    s16 prev = 0;
    s16 side;
    s16 first;
    const RoadBranch *r;
    const Checkpoint *section;
    f32 delta[2];
    f32 normal[2];
    first = 1;
    if (route >= road_graph.branch_count)
        return -1;
    assert(route >= 0);
    r = road_branch_at(route);
    if (r->type == 2) {
        if (who == 0)
            return 0;
        return -1;
    }
    assert(who >= 0 && who < (s32)(sizeof checkpoints / sizeof checkpoints[0]));
    section = &checkpoints[who];
    normal[0] = section->normal_C[0];
    normal[1] = section->normal_C[2];
    for (i = 0; i < r->num; i++) {
        const RoadPoint *point = road_point_at(r, i);
        delta[0] = (f32)(s32)point->x - section->pos_0[0];
        delta[1] = (f32)(s32)point->z - section->pos_0[2];
        if (delta[0] * delta[0] + delta[1] * delta[1] <= (f32)section->radius2) {
            if (delta[0] * normal[0] + delta[1] * normal[1] < 0.0f)
                side = -1;
            else
                side = 1;
            if (first) {
                prev = side;
                first = 0;
            } else if (prev != side) {
                return i;
            }
        }
    }
    return -1;
}

PPRet pp_thunk_gate_node_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    nat_road_table();
    r.i = (u32)pp_gate_node_cross_find((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_gate_node_cross_find = { "gate_node_cross_find", 0x800BA46Cu, "ii", 'i', 32, pp_thunk_gate_node_cross_find, 'g' };
