/*
 * steer_constants -- derives the steering constants of a car from its parameters.
 *
 * Reads the car's parameter block (Car.tires, a CarSpec) and writes two floats: steergain (the steering gain used by the controls: steer angle = gain *
 * wheel input) = 540 / params.steerratio * a constant, and trail = params.swtpg * params.steerratio / (mass * params.tire_positions[2] / wheelbase).
 *
 * ROM: 0x800D0894
 */
#include "native/types.h"

void steer_constants(Car *m);

void steer_constants(Car *m)
{
    const CarSpec *spec = m->tires;

    m->steergain = (5.4e2f / spec->steerratio) * k_steer.gain_scale;
    m->trail = (spec->swtpg * spec->steerratio) / (m->mass * (spec->tire_positions[2] / m->wheelbase));
}
