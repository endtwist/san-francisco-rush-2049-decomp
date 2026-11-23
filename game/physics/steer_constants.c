/*
 * steer_constants — derives the steering constants of a car from its parameters.
 *
 * Reads the car's parameter block (car+0) and writes two floats: car+0x3C4
 * (the steering gain used by the controls: steer angle = gain * wheel input)
 * = 540 / params[+0x50] * a constant at 0x80124134, and car+0x3C8 = params[+0x54]
 * * params[+0x50] / (mass car+0x5BC * params[+0x90] / wheelbase car+0x5C8).
 *
 * Native: the car is a Car, its parameter record Car.tires (CarSpec unk_50, unk_54, tire_positions[2]); the two results are steergain (+0x3C4) and
 * unk_3C8 (+0x3C8, a member the spec adds to Car).
 *
 * ROM: 0x800D0894 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void steer_constants(Car *m);

/* steer_constants @ 0x800D0894 */
void steer_constants(Car *m)
{
    const CarSpec *spec = m->tires;

    m->steergain = (5.4e2f / spec->steerratio) * k_steer.gain_scale;
    m->trail = (spec->swtpg * spec->steerratio) / (m->mass * (spec->tire_positions[2] / m->wheelbase));
}

PPRet pp_thunk_steer_constants(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    steer_constants((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_steer_constants = { "steer_constants", 0x800D0894u, "i", 'v', 32, pp_thunk_steer_constants, 'g' };
