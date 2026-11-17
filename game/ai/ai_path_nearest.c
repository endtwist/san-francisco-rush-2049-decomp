/*
 * ai_path_nearest — finds the point of an AI path nearest to a position.
 *
 * Searches a window of 2*win+1 points (win = max(difference, 5)) around the
 * expected index on path `cur`, wrapping at the point count; the expected
 * index is the current point shifted by the difference between the paths'
 * row start indices. Distances are squared (float of the s16 differences)
 * and the first strict minimum wins. After the last point the scan
 * continues at the start index of the last row. Returns the best index.
 * The ROM has no frame of its own and spills its four register arguments
 * into the caller's argument area; this port does the same, so the spill
 * is visible in memory. Called by ai_path_search.
 *
 * ROM: 0x800E4300 (540 bytes)
 */
#include "ai/ai.h"

#define AI_ROWS   0x80151CE8u
#define AI_PATHS  0x8012E5E8u

s32 ai_path_nearest(u32 pos, u32 a_prev, u32 a_pt, u32 a_row, u32 a_cur)
{
    /* the ROM has no frame of its own: it spills its four register
     * arguments into the caller's argument area (sw a1,0xC / t2,4 / t0,0x10 /
     * t5,8 of sp) before narrowing them; modelled, it is visible memory */
    STW(pp_sp + 0xC, (s32)a_row);
    STW(pp_sp + 0x4, (s32)a_prev);
    STW(pp_sp + 0x10, (s32)a_cur);
    STW(pp_sp + 0x8, (s32)a_pt);
    s16 prev = (s16)a_prev, pt = (s16)a_pt, row = (s16)a_row, cur = (s16)a_cur;
    u32 ent = AI_ROWS + (u32)(s32)row * 80u;
    s16 d = (s16)(LDH(ent + 48 + 2 * (u32)(s32)cur) - LDH(ent + 48 + 2 * (u32)(s32)prev));
    s16 diff;
    if (row + 1 == LDH(AI_ROWS + 8))
        diff = (s16)((LDUH(AI_PATHS + 8 * (u32)(s32)cur) - LDUH(AI_PATHS + 8 * (u32)(s32)prev)) - d);
    else
        diff = (s16)((LDH(ent + 80 + 48 + 2 * (u32)(s32)cur) - LDH(ent + 80 + 48 + 2 * (u32)(s32)prev)) - d);
    if (diff < 0)
        diff = (s16)-diff;
    f32 bestd = RO_F32(0x8012443Cu);
    s16 best = 0;
    s16 win = diff < 5 ? 5 : diff;
    s32 i = pt + d - win;
    while (i < 0) i += LDUH(AI_PATHS + 8 * (u32)(s32)cur);
    while (i >= LDUH(AI_PATHS + 8 * (u32)(s32)cur)) i -= LDUH(AI_PATHS + 8 * (u32)(s32)cur);
    win = (s16)(win * 2 + 1);
    s32 k = 0;
    if (win > 0) {
        for (;;) {
            u32 p = LDUW(AI_PATHS + 8 * (u32)(s32)cur + 4) + (u32)i * 8u;
            f32 dx = (f32)(LDH(p + 0) - LDH(pos + 0));
            f32 dy = (f32)(LDH(p + 2) - LDH(pos + 2));
            f32 dz = (f32)(LDH(p + 4) - LDH(pos + 4));
            f32 dist = dx * dx + dy * dy + dz * dz;
            if (dist < bestd) {
                bestd = dist;
                best = (s16)i;
            }
            if (i == LDUH(AI_PATHS + 8 * (u32)(s32)cur) - 1)
                i = LDH(AI_ROWS + (u32)(s32)LDH(AI_ROWS + 2) * 80u + 48 + 2 * (u32)(s32)cur);
            else
                i++;
            if (++k == win)
                break;
        }
    }
    return best;
}
