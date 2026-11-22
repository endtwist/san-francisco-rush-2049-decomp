/*
 * ai_path_nearest — finds the point of an AI path nearest to a position.
 *
 * Searches a window of 2*win+1 points (win = max(difference, 5)) around the
 * expected index on path `cur`, wrapping at the point count; the expected
 * index is the current point shifted by the difference between the paths'
 * row start indices. Distances are squared (float of the s16 differences)
 * and the first strict minimum wins. After the last point the scan
 * continues at the start index of the last row. Returns the best index.
 * Called by ai_path_search.
 *
 * ROM: 0x800E4300 (540 bytes)
 * Native: the position is the s16 triple of the caller, the rows are checkpoints[row] (ai_checkpoint_reach: the point count each path has reached by the row), the point counts
 * route_count(path), the points ai_route_point(path, index) and the constants ai_path_consts. The ROM has no frame of its own and spills its four register arguments into the
 * caller's argument area: the emulated stack is no state and the spill is not kept. ai_path_nearest (the registry entry the ROM callers use) takes the position as the address of
 * the caller's s16 triple.
 */
#include "ai/ai.h"
#include "ai/ai_route.h"
#include "native/nat_bounds.h"

s32 pp_ai_path_nearest(const s16 *pos, s32 a_prev, s32 a_pt, s32 a_row, s32 a_cur);

s32 pp_ai_path_nearest(const s16 *pos, s32 a_prev, s32 a_pt, s32 a_row, s32 a_cur)
{
    s16 prev = (s16)a_prev, pt = (s16)a_pt, row = (s16)a_row, cur = (s16)a_cur;
    const Checkpoint *ent = &NAT_AT(checkpoints, row);
    s16 d = (s16)(ai_checkpoint_reach(ent, cur) - ai_checkpoint_reach(ent, prev));
    s16 diff;
    f32 bestd;
    s16 best = 0;
    s16 win;
    s32 i;
    s32 k = 0;

    if (row + 1 == cp_hdr.count)
        diff = (s16)((route_count(cur) - route_count(prev)) - d);
    else
        diff = (s16)((ai_checkpoint_reach(&NAT_AT(checkpoints, row + 1), cur) - ai_checkpoint_reach(&NAT_AT(checkpoints, row + 1), prev)) - d);
    if (diff < 0)
        diff = (s16)-diff;
    bestd = ai_path_consts[AI_NEAREST_START];
    win = diff < 5 ? 5 : diff;
    i = pt + d - win;
    while (i < 0)
        i += route_count(cur);
    while (i >= route_count(cur))
        i -= route_count(cur);
    win = (s16)(win * 2 + 1);
    if (win > 0) {
        for (;;) {
            NlRoutePt8 p = ai_route_point(cur, i);
            f32 dx = (f32)(p.x - pos[0]);
            f32 dy = (f32)(p.y - pos[1]);
            f32 dz = (f32)(p.z - pos[2]);
            f32 dist = dx * dx + dy * dy + dz * dz;

            if (dist < bestd) {
                bestd = dist;
                best = (s16)i;
            }
            if (i == route_count(cur) - 1)
                i = cp_first_point(&NAT_AT(checkpoints, cp_hdr.loop_checkpoint), cur);
            else
                i++;
            if (++k == win)
                break;
        }
    }
    return best;
}

/* the registry entry: the position is the address of the caller's s16 triple */
s32 ai_path_nearest(u32 pos, u32 a_prev, u32 a_pt, u32 a_row, u32 a_cur)
{
    u32 w0 = nat_peek_u32(pos & ~3u), w1 = nat_peek_u32((pos & ~3u) + 4u);
    s16 p[3];

    if (pos & 2u) {
        p[0] = (s16)(w0 & 0xFFFFu);
        p[1] = (s16)(w1 >> 16);
        p[2] = (s16)(w1 & 0xFFFFu);
    } else {
        p[0] = (s16)(w0 >> 16);
        p[1] = (s16)(w0 & 0xFFFFu);
        p[2] = (s16)(w1 >> 16);
    }
    return pp_ai_path_nearest(p, (s32)a_prev, (s32)a_pt, (s32)a_row, (s32)a_cur);
}
