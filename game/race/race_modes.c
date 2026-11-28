/*
 * race_route_progress — mode-5 progress along the route.
 *
 * Finds the route point closest to record 0's position among the route points (three s16, stride 6), rounds to the even segment start, steps one
 * segment back when record 0 is behind it, and keeps the maximum progress in cars[0].path_node. The best index is not set before the search.
 *
 * ROM: 0x800D169C (556 bytes)
 * Native: the points are route_pts->pts[] (RoadPoint) and the count map_net; the position is game_car[0].pos. The original leaves the best index
 * unset when no point is nearer than route_search_start_distance (or the route is empty): it then uses the word its frame slot still holds. Here the
 * index starts as ROUTE_BEST_UNSET, the value that word is taken to hold.
 */
#include "native/types.h"
#include "native/layout.h"
#include "native/array_bounds.h"

void race_route_progress(void);

#define ROUTE_BEST_UNSET 0      /* the best index when the search sets none (the original's stale frame word) */

static void progress_max(s32 idx)
{
    if (cars[0].path_node < idx)
        cars[0].path_node = (s16)idx;
}

void race_route_progress(void)
{
    s32 n = map_net;
    f32 x = game_car[0].pos[0];
    f32 y = game_car[0].pos[1];
    f32 z = game_car[0].pos[2];
    f32 best = route_search_start_distance;
    s32 idx = ROUTE_BEST_UNSET;
    const RoadPoint *pt;

    if (n > 0) {
        s32 found = idx;
        s32 i;

        for (i = 0; i < n; i++) {
            const RoadPoint *p = &ARRAY_AT(route_pts->pts, i);
            f32 dx = (f32)p->x - x;
            f32 dy = (f32)p->y - y;
            f32 dz = (f32)p->z - z;
            f32 d = dx * dx + dy * dy + dz * dz;

            if (d < best) {
                best = d;
                found = i;
            }
        }
        idx = found;
    }
    if (idx & 1) {
        progress_max(idx - 1);
        return;
    }

    pt = &ARRAY_AT(route_pts->pts, idx);
    {
        const RoadPoint *next = &ARRAY_AT(route_pts->pts, idx + 1);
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
