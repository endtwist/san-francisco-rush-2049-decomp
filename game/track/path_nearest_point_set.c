/*
 * path_nearest_point_set — snaps a car's route marker to the nearest path point of its section.
 *
 * The reference point is entry "point" of the position list selected by
 * selector (0x801407FC, 16-byte entries), or of the path points at 0x801407F4
 * when selector is negative. It searches the 8-byte search points of the car's
 * path (0x8012E5EC, range from the waypoint indices of the state's next and
 * previous waypoints) for the one nearest to it, then steps that point forward
 * once per player index with path_section_next and calls car_route_marker_init
 * with the result.
 *
 * ROM: 0x800C4CF8 (624 bytes)
 */
#include "pp_rt.h"

void pp_path_nearest_point_set(u32 state, s16 selector, s16 point);

/* path_nearest_point_set @ 0x800C4CF8 */
void pp_path_nearest_point_set(u32 state, s16 selector, s16 point)
{
    {
        f32 x;
        f32 y;
        f32 z;
        f32 best;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 distance;
        u32 position;
        u32 scan;
        u32 region;
        s32 stop;
        s16 nextPoint;
        s32 i;
        best = pp_ld_f32(0x80123F88u);
        if (selector >= 0)
            {
                position = pp_ld_u32(pp_ld_u32(0x801407FCu) + (u32)selector * 16u + 12 /*PositionEntry.points*/) + (u32)point * 6u;
                x = (f32)pp_ld_s16(position + 0 /*Position.x*/);
                y = (f32)pp_ld_s16(position + 2 /*Position.y*/);
                z = (f32)pp_ld_s16(position + 4 /*Position.z*/);
            }
        else
            {
                x = (f32)pp_ld_s16(pp_ld_u32(0x801407F4u) + (u32)point * 6u + 0 /*Position.x*/);
                y = (f32)pp_ld_s16(pp_ld_u32(0x801407F4u) + (u32)point * 6u + 2 /*Position.y*/);
                z = (f32)pp_ld_s16(pp_ld_u32(0x801407F4u) + (u32)point * 6u + 4 /*Position.z*/);
            }
        region = 0x80152818u + (u32)pp_ld_s16(state + 1990 /*State.player*/) * 952u + 788 /*Player.region*/;
        if (pp_ld_s16(state + 2020 /*State.previous*/) < pp_ld_s16(state + 2018 /*State.next*/))
            stop = pp_ld_u16(0x8012E5E8u + (u32)pp_ld_s16(region + 40 /*Region.path*/) * 8u + 0 /*CountEntry.count*/);
        else
            stop = pp_ld_s16(0x80151D18u + (u32)pp_ld_s16(state + 2020 /*State.previous*/) * 80u + 0 /*Waypoint.index*/ + (u32)pp_ld_s16(region + 40 /*Region.path*/) * 2u);
        i = pp_ld_s16(0x80151D18u + (u32)pp_ld_s16(state + 2018 /*State.next*/) * 80u + 0 /*Waypoint.index*/ + (u32)pp_ld_s16(region + 40 /*Region.path*/) * 2u);
        point = 0;
        if (i < stop)
            {
                scan = pp_ld_u32(0x8012E5ECu + (u32)pp_ld_s16(region + 40 /*Region.path*/) * 8u + 0 /*PointEntry.points*/) + (u32)i * 8u;
                do
                    {
                        dx = (f32)pp_ld_s16(scan + 0 /*SearchPoint.x*/) - x;
                        dy = (f32)pp_ld_s16(scan + 2 /*SearchPoint.y*/) - y;
                        dz = (f32)pp_ld_s16(scan + 4 /*SearchPoint.z*/) - z;
                        distance = (dx * dx + dy * dy) + dz * dz;
                        if (distance < best)
                            {
                                best = distance;
                                point = (s16)i;
                            }
                        i++;
                        ({ u32 _o = scan; scan += 8u; _o; });
                    }
                while (i < stop);
            }
        i = 0;
        while (i < pp_ld_s16(state + 1990 /*State.player*/))
            {
                nextPoint = (s16)pp_call_i(0x800B9338u, "ii", "path_section_next", 2, pp_ai((u32)point), pp_ai((u32)pp_ld_s16(region + 40 /*Region.path*/)));
                i++;
                point = nextPoint;
            }
        pp_call_v(0x800C4C9Cu, "ii", "car_route_marker_init", 2, pp_ai(state), pp_ai((u32)point));
    }
}

PPRet pp_thunk_path_nearest_point_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_path_nearest_point_set(a[0].v.i, (s16)a[1].v.i, (s16)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_path_nearest_point_set = { "path_nearest_point_set", 0x800C4CF8u, "iii", 'v', 32, pp_thunk_path_nearest_point_set, 'g' };
