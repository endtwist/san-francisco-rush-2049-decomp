/*
 * gate_road_cross_find — finds the path point where a gate crosses the road.
 *
 * The gate is a checkpoint record (position, direction, squared radius). It walks the closed loop of road
 * path points (6 bytes each, map_net of them), computing the squared horizontal distance to the gate and
 * which side of the gate's direction each point is on. It returns the index of the first point that, with
 * its predecessor, is within the radius and on the other side; if no crossing is found it returns the index
 * of the nearest point it saw. The original kept the nearest index in a stack slot of the ROM's frame; the
 * native function starts it at 0 (a point is always nearer than the starting 1e20 unless the gate lies
 * about 1e10 units away).
 *
 * The point list is a typed parameter (the registry thunk gathers it from the loaded road); a gate index
 * outside the 10 checkpoints or a point index outside the list is a fault.
 *
 * ROM: 0x800BA61C (424 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 gate_road_cross_find(const RoadPointV *points, s32 count, s16 gate_index);

s16 gate_road_cross_find(const RoadPointV *points, s32 count, s16 gate_index)
{
    const Checkpoint *gate = &checkpoints[nat_idx(gate_index, 10)];
    f32 prevDist = 0.0f;
    f32 minDist;
    f32 dist;
    f32 dx, dz;
    f32 dirx = gate->normal_C[0];
    f32 dirz = gate->normal_C[2];
    s16 best = 0;
    s16 prevSide = 0;
    s16 side;
    s16 i;
    s16 j;

    minDist = 1.0e20f;
    for (i = -1, j = 0; i < count; j++, i++) {
        if (j == count)
            j = 0;
        dx = (f32)(s32)points[nat_idx(j, (u32)count)].x - gate->pos_0[0];
        dz = (f32)(s32)points[nat_idx(j, (u32)count)].z - gate->pos_0[2];
        dist = dx * dx + dz * dz;
        if (dx * dirx + dz * dirz < 0.0f)
            side = -1;
        else
            side = 1;
        if (dist < minDist) {
            minDist = dist;
            best = j;
        }
        if (i >= 0 && dist <= (f32)gate->radius2 && prevDist <= (f32)gate->radius2 && side != prevSide)
            break;
        prevDist = dist;
        prevSide = side;
    }
    if (i == count)
        return best;
    return j;
}

PPRet pp_thunk_gate_road_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s32 count = (s32)map_net;
        RoadPointV *pts = nt_get_points(route_pts ? nat_map_n64(route_pts) : 0, count);

        r.i = (u32)(s32)gate_road_cross_find(pts, count, (s16)a[0].v.i);
        free(pts);
    }
    return r;
}
const PPPortInfo pp_info_gate_road_cross_find = { "gate_road_cross_find", 0x800BA61Cu, "i", 'i', 16, pp_thunk_gate_road_cross_find, 'g' };
