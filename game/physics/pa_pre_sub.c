/*
 * autoshift (autoshift) — automatic gear selection.
 *
 * Called from the pre-phase when the car's autotrans flag is set. factor = (throttle + 3) / 4; the upshift and
 * downshift engine speeds are the tune gain (+0x14 of the car's tune record, the word at car+4) times the up and down rates
 * (+0xAC, +0xB0 of the car's params record, the word at car+0) times factor. The records are per-car-type tune tables in the
 * block the model names snd_priority_tree (and the placeholder blocks next to it): the model has no struct for a record, so
 * the three words are read through the address map (nat_peek_u32), as nat_heap.c reads heap words. If the commanded gear is 0 or -1 it is copied to the current gear. Otherwise, from neutral or reverse it picks a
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

void autoshift(Car *car);

static f32 tune_f32(u32 n64)
{
    u32 w = nat_peek_u32(n64);
    f32 f;
    memcpy(&f, &w, sizeof f);
    return f;
}

void autoshift(Car *car)
{
    f32 fact = (car->throttle + 3.0f) * 0.25f;
    u32 params = car->tires, tune = car->params;
    f32 gain = tune_f32(tune + 0x14);
    f32 up = gain * tune_f32(params + 0xAC) * fact;
    f32 down = gain * tune_f32(params + 0xB0) * fact;
    s16 cmd = car->commandgear;
    u32 addr;
    if (cmd == 0 || cmd == -1) {
        car->gear_3F4 = cmd;
        return;
    }
    addr = nat_map_n64(car);
    if (car->gear_3F4 == 0 || car->gear_3F4 == -1)
        find_best_gear(addr, up, down);
    if (car->engangvel > up)
        upshift(addr);
    if (car->engangvel < down)
        downshift(addr);
}

PPRet pp_thunk_autoshift(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    autoshift((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_autoshift = { "autoshift", 0x800E31D4u, "i", 'v', 32, pp_thunk_autoshift, 'h' };
