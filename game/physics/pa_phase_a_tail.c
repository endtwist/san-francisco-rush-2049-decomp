/* game/physics/pa_phase_a_tail.c — 0x800CED3C (816 bytes): car-vs-car
 * contact test, the tail of phase A and called by the sim step for cars not
 * stepped this tick (docs/067). Was "phase_a_tail" (a GC_STUB); the
 * generated port carries the misattributed name menu_audio_settings.
 *
 *   return if (s8 [0x8017A4D8] && mode [0x8014A110] != 1), if car+0x7EA == 0,
 *   or if mode == 2.
 *   for every later car o (car + 0x808 .. < 0x8014D280, the 6-car array end)
 *   with s16 o+0x7C8 and s8 o+0x7EA set:
 *     d = pos car+0x794 - pos o+0x794 ; l = 0 + dx² + dy² + dz²
 *     skip if l > (radius car+0x654 + radius o+0x654)²
 *     for each of the 4 corners c of car (car+0xF4 + 12k):
 *       p = M(car)·c (0x8009E820, basis car+0x7A0) + pos(car) - pos(o)
 *       q = M(o)ᵀ·p (0x800A61B0, basis o+0x7A0)
 *       0x800CEC8C(o, &q, 5.0) -> 0x800CE358(car, car, o, &d, &q, 5.0); return
 *     the same with the roles swapped (o's corners in car's frame):
 *       -> 0x800CE358(car, o, car, &d, &q, 5.0); return
 * 5.0 is a ROM immediate; the end address is the ROM's lui/addiu constant. */
#include "physics/physai.h"

#define G_TAIL_LOCK  0x8017A4D8u
#define G_MODE       0x8014A110u
#define CARS_END     0x8014D280u

/* corner c of a (in a's frame) relative to b, in b's frame -> q; nonzero hit */
static int corner_hits(u32 a, u32 b, u32 c, u32 p, u32 q)
{
    pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(c), pp_ai(p), pp_ai(a + 0x7A0));
    for (u32 k = 0; k < 3; k++) STF(p + 4 * k, LDF(a + 0x794 + 4 * k) + LDF(p + 4 * k));
    for (u32 k = 0; k < 3; k++) STF(p + 4 * k, LDF(p + 4 * k) - LDF(b + 0x794 + 4 * k));
    pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(p), pp_ai(q), pp_ai(b + 0x7A0));
    return (s32)pp_call_i(0x800CEC8Cu, "iif", "PointInBody", 3, pp_ai(b), pp_ai(q), pp_af(5.0f)) != 0;
}

void phys_phase_a_tail(u32 car)
{
    PP_FRAME(fp, 40);
    const u32 d = fp + 0, p = fp + 12, q = fp + 24;
    if (LDB(G_TAIL_LOCK) && LDW(G_MODE) != 1)
        return;
    if (!LDB(car + 0x7EA))
        return;
    if (LDW(G_MODE) == 2)
        return;
    for (u32 o = car + PA_CAR_STRIDE; o < CARS_END; o += PA_CAR_STRIDE) {
        if (!LDH(o + 0x7C8) || !LDB(o + 0x7EA))
            continue;
        for (u32 k = 0; k < 3; k++) STF(d + 4 * k, LDF(car + 0x794 + 4 * k) - LDF(o + 0x794 + 4 * k));
        f32 l = 0.0f;
        for (u32 k = 0; k < 3; k++) l = l + LDF(d + 4 * k) * LDF(d + 4 * k);
        f32 rr = LDF(car + 0x654) + LDF(o + 0x654);
        if (l > rr * rr)
            continue;
        for (u32 c = car + 0xF4; c != car + 0xF4 + 48; c += 12) {
            if (corner_hits(car, o, c, p, q)) {
                pp_call_v(0x800CE358u, "iiiiif", "setFBCollisionForce", 6, pp_ai(car), pp_ai(car), pp_ai(o), pp_ai(d), pp_ai(q),
                          pp_af(5.0f));
                return;
            }
        }
        for (u32 c = o + 0xF4; c != o + 0xF4 + 48; c += 12) {
            if (corner_hits(o, car, c, p, q)) {
                pp_call_v(0x800CE358u, "iiiiif", "setFBCollisionForce", 6, pp_ai(car), pp_ai(o), pp_ai(car), pp_ai(d), pp_ai(q),
                          pp_af(5.0f));
                return;
            }
        }
    }
}
