/* game/ai/ai_path_search.c — 0x800E451C (1588 bytes): AI maxpath search
 * and path-relative position (docs/067). IPA in the ROM: flag in a0, car in
 * s5, nav (AI navigation record) in s6. Called 3x by the AI driver 0x800E4B58.
 *
 * nav: +0 along, +4 across, +8 across of the next segment, +0xC segment
 *      length, +0x20 time of the last path switch, s16 +0x24 point,
 *      +0x26 switch flag, +0x28 selected path, +0x2A preferred path.
 *  1. nav+0x26 >= 0: nav+0x26 = -1, nav+0x20 = race clock [0x801543CC].
 *  2. flag && clock - [0x80154190] > 0.5 && (s16 [0x80154182] == -1 ||
 *     car slot +0x7C6 == s16 [0x801527D8 + 2*[0x80154182]]):
 *     round robin: for up to s16 [0x80152768] steps advance [0x80154182]
 *     (wrap at that count) until the car of that list entry has s16 +0x7CA != 0;
 *     [0x80154190] = clock.
 *     For each of the 4 paths (0x8012E5E8 + 8*cur: u16 count, u32 points of
 *     s16 x,y,z,u8 flag): i = 0x800E4300(pos (s16)car+0x794, nav+0x28,
 *     nav+0x24, row car+0x7E2, cur); p = point i, q = next (0x800B9338);
 *     score = (|p - car|xz² < 400 and |pq| > [0x80124448]: line distance
 *       d < 10 -> 1 - d*[0x8012444C])
 *       + (|v|² - (flag*[0x80124450])²| < [0x80124444] -> (1 - x/thr)*0.5)
 *       + (cur == nav+0x2A) + (heading: |v_xz|² < [0x80124440] -> 1,
 *         else (dir·pq/|pq| + 1) * 0.5);   strict > keeps the first best.
 *     best path != -1 and != nav+0x28: nav+0x24 = its point, +0x26 = -1,
 *     +0x28 = path, +0x20 = clock.
 *  3. v = next - point (path nav+0x28, point nav+0x24) as floats;
 *     nav+0xC = 0x800BDD90(&v) (normalises v); d = car+0x22C/+0x234 - point;
 *     nav+0 = v·d, nav+4 = v x d, nav+8 = v x (next2 - point).
 * The generated port's source reads [0x80152768] as a word: the ROM loads a
 * halfword (lh 0x800E45AC), as here. Constants 0.5, 400, 10, 1 are ROM
 * immediates; the .rodata ones are read from the mirror. */
#include "ai/ai.h"

#define CLOCK      0x801543CCu
#define LAST_T     0x80154190u
#define RR_IDX     0x80154182u
#define RR_LIST    0x801527D8u
#define RR_COUNT   0x80152768u
#define PATHS      0x8012E5E8u

static s16 next_point(s16 i, s16 path)
{
    return (s16)pp_call_i(0x800B9338u, "ii", "path_section_next", 2, pp_ai((u32)(s32)i), pp_ai((u32)(s32)path));
}
static u32 point_addr(s16 path, s16 i) { return LDUW(PATHS + 8 * (u32)(s32)path + 4) + (u32)(s32)i * 8u; }

void ai_path_search(u32 flag, u32 car, u32 nav)
{
    /* the ROM frame (addiu sp,-0xE8): s16 pos[3] at sp+0x60, the segment
     * vector at sp+0x38 (normalised in place by 0x800BDD90); 0x800E4300
     * spills its arguments into sp+4..0x13 of this frame */
    PP_FRAME(fp, 0xE8);
    const u32 pos16 = fp + 0x60, v = fp + 0x38;
    if (LDH(nav + 0x26) >= 0) {
        STH(nav + 0x26, -1);
        STF(nav + 0x20, LDF(CLOCK));
    }
    f32 now = LDF(CLOCK);
    if (flag != 0 && now - LDF(LAST_T) > 0.5f &&
        (LDH(RR_IDX) == -1 || LDH(car + 0x7C6) == LDH(RR_LIST + 2 * (u32)(s32)LDH(RR_IDX)))) {
        s16 i = 0;
        if (LDH(RR_COUNT) > 0) {
            do {
                STH(RR_IDX, (s16)(LDH(RR_IDX) + 1));
                if (!(LDH(RR_IDX) < LDH(RR_COUNT)))
                    STH(RR_IDX, 0);
                if (LDH(PA_CARS + (u32)(s32)LDH(RR_LIST + 2 * (u32)(s32)LDH(RR_IDX)) * PA_CAR_STRIDE + 0x7CA) != 0)
                    break;
                i = (s16)(i + 1);
            } while (i < LDH(RR_COUNT));
        }
        STF(LAST_T, now);
        f32 cx = LDF(car + 0x794), cz = LDF(car + 0x79C);
        s16 best = 0, sel = -1;
        f32 best_score = 0.0f;
        f32 vx = LDF(car + 0x220), vy = LDF(car + 0x224), vz = LDF(car + 0x228);
        f32 len = vx * vx + vz * vz;
        f32 dir0, dir1, dir2;
        if (len < RO_F32(0x80124440u)) {
            dir2 = 0.0f; dir0 = 0.0f; dir1 = 0.0f;
        } else {
            f32 inv = 1.0f / sqrtf(len);
            dir2 = inv;
            dir1 = vz * inv;
            dir0 = vx * inv;
        }
        f32 thr = RO_F32(0x80124444u);
        f32 tot = vy * vy + len;
        f32 tm = now;
        for (s16 cur = 0; cur != 4; cur++) {
            f32 score = 0.0f;
            STH(pos16 + 0, (s16)pp_f2i_s32(LDF(car + 0x794)));
            STH(pos16 + 2, (s16)pp_f2i_s32(LDF(car + 0x798)));
            STH(pos16 + 4, (s16)pp_f2i_s32(LDF(car + 0x79C)));
            s16 pi = (s16)pp_call_i(0x800E4300u, "iiiii", "ai_path_nearest", 5, pp_ai(pos16), pp_ai((u32)(s32)LDH(nav + 0x28)),
                                    pp_ai((u32)(s32)LDH(nav + 0x24)), pp_ai((u32)(s32)LDH(car + 0x7E2)), pp_ai((u32)(s32)cur));
            u32 p0 = point_addr(cur, pi);
            f32 pz = (f32)LDH(p0 + 4), px = (f32)LDH(p0 + 0);
            u32 p1 = point_addr(cur, next_point(pi, cur));
            f32 dz = pz - cz, dx = px - cx;
            f32 qz = (f32)LDH(p1 + 4), qx = (f32)LDH(p1 + 0);
            if (dz * dz + dx * dx < 400.0f) {
                f32 ex = px - qx, ez = pz - qz, nz = -ez;
                f32 l = sqrtf(ex * ex + nz * nz);
                if (RO_F32(0x80124448u) < l) {
                    f32 d = fabsf((ex * cz + nz * cx) + (px * ez - pz * ex)) / l;
                    if (d < 10.0f)
                        score = 1.0f - d * RO_F32(0x8012444Cu);
                }
            }
            f32 fl = (f32)LDUB(point_addr(cur, pi) + 6);
            f32 sp = fl * RO_F32(0x80124450u);
            f32 e = fabsf(tot - sp * sp);
            if (e < thr)
                score = score + (1.0f - e / thr) * 0.5f;
            if (cur == LDH(nav + 0x2A))
                score = score + 1.0f;
            if (dir2 == 0.0f) {
                score = score + 1.0f;
            } else {
                f32 sz = qz - pz, sx = qx - px;
                f32 inv = 1.0f / sqrtf(sz * sz + sx * sx);
                score = score + ((dir1 * (sz * inv) + dir0 * (sx * inv)) + 1.0f) * 0.5f;
            }
            if (best_score < score) {
                best_score = score;
                best = pi;
                sel = cur;
            }
        }
        if (sel != -1 && sel != LDH(nav + 0x28)) {
            STH(nav + 0x24, best);
            STH(nav + 0x26, -1);
            STH(nav + 0x28, sel);
            STF(nav + 0x20, tm);
        }
    }
    s16 path = LDH(nav + 0x28);
    u32 p0 = point_addr(path, LDH(nav + 0x24));
    s16 n1 = next_point(LDH(nav + 0x24), LDH(nav + 0x28));
    u32 p1 = point_addr(LDH(nav + 0x28), n1);
    STF(v + 0, (f32)(LDH(p1 + 0) - LDH(p0 + 0)));
    STF(v + 4, (f32)(LDH(p1 + 4) - LDH(p0 + 4)));
    STF(nav + 0xC, pp_call_f(0x800BDD90u, "i", "vec2_normalize", 1, pp_ai(v)));
    f32 dx = LDF(car + 0x22C) - (f32)LDH(p0 + 0);
    f32 dz = LDF(car + 0x234) - (f32)LDH(p0 + 4);
    STF(nav + 0, LDF(v + 0) * dx + dz * LDF(v + 4));
    STF(nav + 4, dx * LDF(v + 4) - LDF(v + 0) * dz);
    u32 p2 = point_addr(LDH(nav + 0x28), next_point(n1, LDH(nav + 0x28)));
    STF(nav + 8, (f32)(LDH(p2 + 0) - LDH(p0 + 0)) * LDF(v + 4) - LDF(v + 0) * (f32)(LDH(p2 + 4) - LDH(p0 + 4)));
}
