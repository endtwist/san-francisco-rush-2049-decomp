/*
 * autoshift -- automatic gear selection.
 *
 * Called from the pre-phase when the car's autotrans flag is set. factor = (throttle + 3) / 4; the upshift and downshift engine speeds are the tune
 * gain (CarTuning.shift_angvel_gain, car->params) times the up and down rates (CarSpec.upshiftangvel and downshiftangvel, car->tires) times factor.
 * If the commanded gear is 0 or -1 it is copied to the current gear. Otherwise, from neutral or reverse it picks a gear with find_best_gear; engine
 * speed above the upshift speed calls upshift and below the downshift speed calls downshift.
 *
 * ROM: 0x800E31D4
 */
#include "native/types.h"

void autoshift(Car *car);
void find_best_gear(Car *m, f32 limit, f32 unused);
void upshift(Car *car);
void downshift(Car *car);

void autoshift(Car *car)
{
    f32 fact = (car->throttle + 3.0f) * 0.25f;
    const CarSpec *params = car->tires;
    const CarTuning *tune = car->params;
    f32 gain = tune->shift_angvel_gain;
    f32 up = gain * params->upshiftangvel * fact;
    f32 down = gain * params->downshiftangvel * fact;
    s16 cmd = car->commandgear;
    if (cmd == 0 || cmd == -1) {
        car->gear = cmd;
        return;
    }
    if (car->gear == 0 || car->gear == -1)
        find_best_gear(car, up, down);
    if (car->engangvel > up)
        upshift(car);
    if (car->engangvel < down)
        downshift(car);
}
