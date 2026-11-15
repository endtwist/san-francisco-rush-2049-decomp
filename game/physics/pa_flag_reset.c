/* gamecore/physics/pa_flag_reset.c — 0x800CF290 (228 bytes): re-normalise
 * the car's rotation matrix (docs/067). Was "car_flag_reset" (a GC_STUB in
 * gamecore; the generated port carries the misattributed name
 * menu_video_settings). Called by the integrator 0x800D0424 and 0x800CF3CC.
 *
 * For each row r of the 3x3 matrix at car+0x2EC (rows +0x2EC/+0x2F8/+0x304):
 *   k = 0x8008B424(row) (1/|row|, floored) * [0x80124118 + 4r]
 *   row *= k
 * The three .rodata factors (1.00025 each in the ROM image) are read from
 * the mirror at the ROM's addresses. */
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
