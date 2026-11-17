/*
 * car_orientation_renormalize — re-normalises the car's rotation matrix.
 *
 * For each of the three rows of the matrix at car+0x2EC, scales the row by
 * 1/|row| times a constant (three factors at 0x80124118, each slightly above 1).
 * Called by the integrator and by init_road.
 *
 * ROM: 0x800CF290 (228 bytes)
 */
#include "physics/physai.h"

void phys_flag_reset(u32 car)
{
    for (u32 r = 0; r < 3; r++) {
        u32 row = car + 0x2EC + 12 * r;
        f32 k = pp_call_f(0x8008B424u, "i", "vec3_inv_len", 1, pp_ai(row)) * RO_F32(0x80124118u + 4 * r);
        STF(row + 0, LDF(row + 0) * k);
        STF(row + 4, LDF(row + 4) * k);
        STF(row + 8, LDF(row + 8) * k);
    }
}
