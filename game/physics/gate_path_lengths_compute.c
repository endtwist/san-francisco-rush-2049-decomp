/*
 * gate_path_lengths_compute — computes the length of each route section.
 *
 * Walks the checkpoint records (checkpoints[], count in cp_hdr.count) twice: pass 0 stores each section's length in
 * timer_a, pass 1 in timer_b. A section runs from its first route point (path 0) to the first point of the next
 * checkpoint (the point count of the route when the next checkpoint is not ahead); its length is the sum of the segment lengths of
 * the route points (8 bytes each: x, y, z as s16, a speed byte at +6), each divided by (speed * route_speed_scale). The last segment
 * of a section ends at path_point_next of its start point (the call is made once per axis, three times in a row, as the ROM does).
 * Pass 0 starts at the arming checkpoint, pass 1 at the finish checkpoint; both walk the loop until the finish checkpoint is
 * reached (pass 0 walks it a second time when the arming checkpoint is not 0). It then sets cp_hdr.start_time to timer_a of
 * checkpoint 0 plus 10 and adds one thirtieth of the sum of the timer_b values of the loop (finish checkpoint round the
 * loop) to it and to timer_b of the finish checkpoint. The IPA callers pass no arguments.
 *
 * The route points are a typed parameter (the registry thunk gathers them from the loaded route 0: the walk reads the point count
 * only where a section wraps, so the points are bounded by what an s16 index can name, not by the count).
 * dc-const: 8012E5E8=00280000   (route 0 has 40 points in the seeds: the point count is read only where a section wraps, so no recorded word held it for the other calls)
 *
 * ROM: 0x800B93A8 (920 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_track_b6.h"
#include "rom_calls.h"
#undef path_point_next   /* the converted function, called directly */

/* a route point with its speed byte */
typedef struct RoutePtW { s16 x, y, z; u8 speed; } RoutePtW;

/* an s16 point index names at most this many points of the route */
#define ROUTE_PTS_MAX 32768

void gate_path_lengths_compute(const RoutePtW *pts);
s16 path_point_next(s16 point, s16 path);

/* the weighted length of the segment from point a to point b */
static f32 segment_time(const RoutePtW *pts, s32 a, s32 b)
{
    const RoutePtW *p = &pts[nat_idx(a, ROUTE_PTS_MAX)];
    const RoutePtW *q = &pts[nat_idx(b, ROUTE_PTS_MAX)];
    f32 dx = (f32)(q->x - p->x);
    f32 dy = (f32)(q->y - p->y);
    f32 dz = (f32)(q->z - p->z);

    return sqrtf(dz * dz + (dx * dx + dy * dy)) / ((f32)p->speed * route_speed_scale);
}

void gate_path_lengths_compute(const RoutePtW *pts)
{
    s32 pass;
    s16 finish = cp_hdr.finish_checkpoint;
    s16 cur, next;
    s16 sum_cp;
    f32 sum, third;

    for (pass = 0; pass < 2; pass++) {
        /* the second lap of pass 0 is taken unless the arming checkpoint is 0 (then it ends at the first return to finish) */
        s32 done_lap = cp_hdr.arming_checkpoint == 0 || pass != 0;

        cur = pass == 0 ? cp_hdr.arming_checkpoint : finish;
        for (;;) {
            Checkpoint *c = &checkpoints[nat_idx(cur, 10)];
            s32 stop;
            s16 i;
            f32 len = 0.0f;
            s16 n0, n1, n2;
            const RoutePtW *p;
            f32 dx, dy, dz;

            next = (s16)(cur + 1);
            if (cur + 1 == cp_hdr.count)
                next = cp_hdr.loop_checkpoint;
            if (next < cur)
                stop = route_count(0);
            else
                stop = (u16)cp_first_point(&checkpoints[nat_idx(next, 10)], 0);
            stop -= 1;
            i = cp_first_point(c, 0);
            for (; i < stop; i = (s16)(i + 1))
                len += segment_time(pts, i, i + 1);
            /* the closing segment: the next point comes from path_point_next, asked once per axis */
            n0 = (s16)path_point_next(i, 0);
            n1 = (s16)path_point_next(i, 0);
            n2 = (s16)path_point_next(i, 0);
            p = &pts[nat_idx(i, ROUTE_PTS_MAX)];
            dx = (f32)(pts[nat_idx(n0, ROUTE_PTS_MAX)].x - p->x);
            dy = (f32)(pts[nat_idx(n1, ROUTE_PTS_MAX)].y - p->y);
            dz = (f32)(pts[nat_idx(n2, ROUTE_PTS_MAX)].z - p->z);
            len += sqrtf(dz * dz + (dx * dx + dy * dy)) / ((f32)p->speed * route_speed_scale);
            *(pass == 0 ? &c->timer_a : &c->timer_b) = (s16)pp_f2i_s32(len);
            cur = next;
            if (next != finish)
                continue;
            if (done_lap)
                break;
            done_lap = 1;
        }
    }

    sum_cp = finish;
    cp_hdr.start_time = (s16)(checkpoints[0].timer_a + 10);
    sum = 0.0f;
    do {
        next = (s16)(sum_cp + 1);
        sum += (f32)checkpoints[nat_idx(sum_cp, 10)].timer_b;
        if (sum_cp == cp_hdr.count - 1)
            next = cp_hdr.loop_checkpoint;
        sum_cp = next;
    } while (next != finish);
    third = sum / 30.0f;
    cp_hdr.start_time = (s16)pp_f2i_s32((f32)cp_hdr.start_time + third);
    checkpoints[nat_idx(finish, 10)].timer_b = (s16)pp_f2i_s32((f32)checkpoints[nat_idx(finish, 10)].timer_b + third);
}

PPRet pp_thunk_gate_path_lengths_compute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        u32 base = routes[0].points ? nat_map_n64(routes[0].points) : 0;
        RoutePtW *pts = (RoutePtW *)calloc(ROUTE_PTS_MAX, sizeof *pts);
        s32 i;

        for (i = 0; i < ROUTE_PTS_MAX; i++) {
            u32 a = base + 8u * (u32)i;

            if ((base & 3u) == 0) {
                u32 w0 = nt_word(a), w1 = nt_word(a + 4);

                pts[i].x = (s16)(w0 >> 16);
                pts[i].y = (s16)w0;
                pts[i].z = (s16)(w1 >> 16);
                pts[i].speed = (u8)(w1 >> 8);
            } else {
                pts[i].x = nt_get_s16(a);
                pts[i].y = nt_get_s16(a + 2);
                pts[i].z = nt_get_s16(a + 4);
                pts[i].speed = nt_get_u8(a + 6);
            }
        }
        gate_path_lengths_compute(pts);
        free(pts);
    }
    return r;
}
const PPPortInfo pp_info_gate_path_lengths_compute = { "gate_path_lengths_compute", 0x800B93A8u, "", 'v', 32, pp_thunk_gate_path_lengths_compute, 'g' };
