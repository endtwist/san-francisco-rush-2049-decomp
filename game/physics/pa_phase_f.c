/* gamecore/physics/pa_phase_f.c — pipeline phase F, 0x800E1540 (96 bytes):
 * linear acceleration from the summed force, then the angular term
 * (docs/067).
 *
 * ROM:  s = [0x80142764] / car+0x5BC          (mass scale: global / mass)
 *       car+0x28..0x30 (acceleration) = car+0x10..0x18 (force sum) * s
 *       0x800E1500(car, car+0x1C, car+0x34)   (per-axis: out[i] = type[3+i] * in[i],
 *                                              type = *(car+0); torque -> angular acc)
 * The upstream transcription (car_pipeline.c, removed) had acc *= s: wrong,
 * the ROM reads the force at +0x10. [0x80142764] is BSS (a gravity/scale
 * value the game sets at run time), read from the mirror. */
#include "physics/physai.h"

#define G_FORCE_SCALE  0x80142764u

void phys_phase_f(u32 car)
{
    f32 s = LDF(G_FORCE_SCALE) / LDF(car + 0x5BC);
    STF(car + 0x28, LDF(car + 0x10) * s);
    STF(car + 0x2C, LDF(car + 0x14) * s);
    STF(car + 0x30, LDF(car + 0x18) * s);
    pp_call_v(0x800E1500u, "iii", "torque_to_angacc", 3, pp_ai(car), pp_ai(car + 0x1C), pp_ai(car + 0x34));
}
