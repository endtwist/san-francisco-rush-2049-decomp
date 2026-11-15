/* gamecore/ai/ai_path_nearest.c — 0x800E4300 (540 bytes): nearest point of
 * a maxpath to a position, searched in a window around the expected index
 * (docs/067). Called by the path search 0x800E451C.
 *
 * Args: pos (s16[3] position), prev, pt (current point index), row, cur
 * (path ids, s16; IPA registers a2,t2,t5,a1,t0). The ROM spills t2/t5/a1/t0
 * to the caller's sp+4/+8/+0xC/+0x10 (no frame of its own); so does this port.
 *   rows: 0x80151CE8 + 80*row, s16 start[] at +48 (per-path start index),
 *         s16 +8 row count (row 0), s16 +2 last row (row 0)
 *   paths: 0x8012E5E8 + 8*path: u16 +0 point count, u32 +4 points (s16 x,y,z,pad)
 *   d = start[row][cur] - start[row][prev]
 *   diff = |(row + 1 == count ? n[cur] - n[prev] : start[row+1][cur] -
 *          start[row+1][prev]) - d|
 *   best distance = [.rodata 0x8012443C] (a large value, read from the mirror)
 *   win = max(diff, 5); i = pt + d - win wrapped into [0, n[cur]); 2*win + 1
 *   points scanned: dist = dx² + dy² + dz² (float of the s16 differences),
 *   strict < keeps the first minimum; after the last point i continues at
 *   start[last row][cur]. Returns the best index (s16). */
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
