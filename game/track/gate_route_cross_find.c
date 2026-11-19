/*
 * gate_route_cross_find — finds the point of a path where a gate crosses it.
 *
 * Like gate_road_cross_find, but it walks a path's 8-byte points (the route
 * set `path`) instead of the road points. The gate is a checkpoint record
 * (80 bytes: position x and z, the first and third floats; direction x and z, the
 * first and third floats of the normal; squared radius). It
 * returns the first point that, with its predecessor, is within the radius and
 * on the other side of the gate; failing that, the nearest point seen. The
 * best index lived in a stack slot of the ROM's 56-byte frame; here it is a
 * local that starts at 0.
 *
 * The route points are a typed parameter (the registry thunk gathers them from the loaded route).
 *
 * ROM: 0x800BA2B8 (436 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"

s16 gate_route_cross_find(const Checkpoint *gate, const RoadPointV *points, s32 count);

s16 gate_route_cross_find(const Checkpoint *gate, const RoadPointV *points, s32 count)
{
    f32 dir[2];
    f32 best = 1.0e20f;
    f32 last_dist = 0.0f;
    s16 last_sign = 0;
    s16 closest = 0;
    s16 n, i;

    dir[0] = gate->normal_C[0];
    dir[1] = gate->normal_C[2];
    for (n = -1, i = 0; n < count; i++, n++) {
        f32 d[2];
        f32 dist;
        s16 sign;

        if (i == count)
            i = 0;
        d[0] = (f32)(s32)points[i].x - gate->pos_0[0];
        d[1] = (f32)(s32)points[i].z - gate->pos_0[2];
        dist = d[0] * d[0] + d[1] * d[1];
        sign = d[0] * dir[0] + d[1] * dir[1] < 0.0f ? -1 : 1;
        if (dist < best) {
            best = dist;
            closest = i;
        }
        if (n >= 0 && dist <= (f32)gate->radius2 && last_dist <= (f32)gate->radius2 && sign != last_sign)
            break;
        last_dist = dist;
        last_sign = sign;
    }
    if (n == count)
        return closest;
    return i;
}

PPRet pp_thunk_gate_route_cross_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        s16 gate = (s16)a[0].v.i, path = (s16)a[1].v.i;
        s32 count = route_count(path);
        RoadPointV *pts = nt_get_points_stride(nt_points_addr(routes[nat_idx(path, 4)].points), count, 8);

        r.i = (u32)(s32)gate_route_cross_find(&checkpoints[nat_idx(gate, 10)], pts, count);
        free(pts);
    }
    return r;
}
const PPPortInfo pp_info_gate_route_cross_find = { "gate_route_cross_find", 0x800BA2B8u, "ii", 'i', 16, pp_thunk_gate_route_cross_find, 'g' };
