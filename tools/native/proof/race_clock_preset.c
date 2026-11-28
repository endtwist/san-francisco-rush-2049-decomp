/*
 * race_clock_preset -- sets the race clock and the per-car clocks from a tick count (native version; the worked example of
 * plans/native-conversion.md and a scratch proof of tools/native/diffcheck, never part of game/).
 *
 * The clock starts at -t ticks. The shared tick counter and the race clock take -t and -t * tick_len; each car
 * gets the same values, except in game mode 2 where cars 1.. with a non-zero scale keep their scale and get their own tick
 * count, the clock divided by the scale, rounded half away from zero.
 * Native types: cars[i] is struct Car, the globals are plain C variables (game/native/types.h).
 *
 * ROM: 0x800E762C (176 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/layout.h"

void race_clock_preset(s32 t);

void race_clock_preset(s32 t)
{
    s32 neg = -t;
    framecount = neg;
    f32 k = tick_len;
    f32 clock = (f32)neg * k;
    race_clock = clock;
    s32 mode = game_mode;
    for (int i = 0; i < 6; i++) {
        Car *car = &cars[i];
        f32 scale = car->fastin_modeltime;
        if (mode != 2 || i == 0 || scale == 0.0f) {
            car->fastin_lasttime = neg;
            car->clock = clock;
            car->fastin_modeltime = k;
            continue;
        }
        f32 q = clock / scale;
        car->fastin_lasttime = q < 0.0f ? pp_cv_s32(q - 0.5f) : pp_cv_s32(q + 0.5f);
        car->clock = clock;
    }
}

PPRet pp_thunk_race_clock_preset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    race_clock_preset((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_clock_preset = { "race_clock_preset", 0x800E762Cu, "i", 'v', 32, pp_thunk_race_clock_preset, 'o' };
