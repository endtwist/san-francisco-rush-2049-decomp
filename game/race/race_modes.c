/*
 * race_route_progress — mode-5 progress along the route.
 *
 * Finds the route point closest to record 0's position among the route points
 * (three s16, stride 6), rounds to the even segment start, steps one segment back
 * when record 0 is behind it, and keeps the maximum progress in cars[0].path_node.
 * The best index is not set before the search. With no route points, or none closer
 * than the initial distance, the ROM uses whatever that stack slot holds; the C
 * reads the same slot on purpose.
 *
 * ROM: 0x800D169C (556 bytes)
 * Native: the points are route_pts->pts[] (RoadPoint) and the count map_net; the position is game_car[0].pos. The unset best index is the word of the original's
 * frame (a cell of the shadow stack), read and written back as the original does.
 */
#include "runtime/pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "native/nat_idx.h"
#include "audio/nat_frame.h"
#include "race/race.h"

void race_route_progress(void);

static void progress_max(s32 idx)
{
    if (cars[0].path_node < idx)
        cars[0].path_node = (s16)idx;
}

void race_route_progress(void)
{
    u32 *best_slot = NAT_FRAME_SLOT(0x68, 0x60);   /* the original's best-index word: stale until the search sets it */
    s32 n = map_net;
    f32 x = game_car[0].pos[0];
    f32 y = game_car[0].pos[1];
    f32 z = game_car[0].pos[2];
    f32 best = far_124174;
    s32 idx;
    const RoadPoint *pt;

    if (n > 0) {
        s32 found = (s32)*best_slot;
        s32 i;

        for (i = 0; i < n; i++) {
            const RoadPoint *p = &NAT_AT(route_pts->pts, i);
            f32 dx = (f32)p->x - x;
            f32 dy = (f32)p->y - y;
            f32 dz = (f32)p->z - z;
            f32 d = dx * dx + dy * dy + dz * dz;

            if (d < best) {
                best = d;
                found = i;
            }
        }
        *best_slot = (u32)found;
    }
    idx = (s32)*best_slot;
    if (idx & 1) {
        progress_max(idx - 1);
        return;
    }

    pt = &NAT_AT(route_pts->pts, idx);
    {
        const RoadPoint *next = &NAT_AT(route_pts->pts, idx + 1);
        f32 v0 = (f32)next->x - (f32)pt->x;
        f32 v1 = (f32)next->y - (f32)pt->y;
        f32 v2 = (f32)next->z - (f32)pt->z;
        f32 w0 = game_car[0].pos[0] - (f32)pt->x;
        f32 w1 = game_car[0].pos[1] - (f32)pt->y;
        f32 w2 = game_car[0].pos[2] - (f32)pt->z;
        f32 dot = v2 * w2 + (v0 * w0 + v1 * w1);

        if (dot < 0.0f && idx > 0)
            idx -= 2;
    }
    progress_max(idx);
}
