/*
 * race_clock_preset -- presets the race tick counter and clock to -t (native version, scratch proof of
 * tools/native/diffcheck).
 *
 * Sets the global time offset to -t and, for each of the six cars, its tick offset and scale. In link mode
 * (game_mode == 2) the remote records keep their own scale and get round(t * k / scale).
 *
 * ROM: 0x800E762C (228 bytes)
 */
#include "pp_rt.h"
#include "native/native_state.h"

void race_clock_preset(s32 t);

void race_clock_preset(s32 t)
{
    s32 neg = -t;
    n_time_offset = neg;
    f32 k = n_tick_len;
    f32 clock = (f32)neg * k;
    n_race_clock = clock;
    s32 mode = n_game_mode;
    for (int i = 0; i < 6; i++) {
        NCarClock *car = &n_car_clock[i];
        f32 scale = car->scale;
        if (mode != 2 || i == 0 || scale == 0.0f) {
            car->tick_offset = neg;
            car->clock = clock;
            car->scale = k;
            continue;
        }
        f32 q = clock / scale;
        car->tick_offset = q < 0.0f ? pp_cv_s32(q - 0.5f) : pp_cv_s32(q + 0.5f);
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
