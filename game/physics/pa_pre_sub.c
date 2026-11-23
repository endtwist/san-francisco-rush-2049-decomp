/*
 * autoshift (autoshift) — automatic gear selection.
 *
 * Called from the pre-phase when the car's autotrans flag is set. factor = (throttle + 3) / 4; the upshift and
 * downshift engine speeds are the tune gain (+0x14 of the car's tune record, the word at car+4) times the up and down rates
 * (+0xAC, +0xB0 of the car's params record, the word at car+0) times factor. The records are CarSpec and CarTuning
 * (heap_types.spec): car->tires and car->params. If the commanded gear is 0 or -1 it is copied to the current gear. Otherwise, from neutral or reverse it picks a
 * gear with find_best_gear; engine speed above the upshift speed calls upshift and below the downshift speed calls
 * downshift.
 *
 * ROM: 0x800E31D4 (248 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef autoshift   /* rom_calls.h: the registry call macro of this function */
#undef find_best_gear
#undef upshift
#undef downshift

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

PPRet pp_thunk_autoshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    autoshift((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_autoshift = { "autoshift", 0x800E31D4u, "i", 'v', 32, pp_thunk_autoshift, 'h' };
