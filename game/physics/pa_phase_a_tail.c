/*
 * phys_phase_a_tail — car-vs-car contact test at the end of phase A.
 *
 * Also called by the sim step for cars not stepped this tick. Returns at once if
 * the lock byte at 0x8017A4D8 is set and game_mode is not 1, if car+0x7EA is 0, or
 * if game_mode is 2. Otherwise, for every later car in the six-car array (ending
 * at 0x8014D280) that has car+0x7C8 and +0x7EA set, and whose bounding spheres
 * (radius car+0x654) overlap, it takes each of the four body corners of this car
 * into the other car's frame and calls PointInBody; the first corner inside calls
 * setFBCollisionForce and ends the test. The same is then tried with the roles
 * swapped. The 5.0 passed to both is a ROM immediate.
 *
 * ROM: 0x800CED3C (816 bytes)
 */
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
