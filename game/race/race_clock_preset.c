/*
 * race_clock_preset — presets the race tick counter and clock to -t.
 *
 * Sets the global time offset to -t and, for each of the six cars (stride 0x808
 * from 0x8014A250), its tick offset and scale. In link mode (game_mode == 2) the
 * remote records keep their own scale and get round(t * k / scale).
 *
 * ROM: 0x800E762C (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "race/native_bound.h"

void pp_race_clock_preset(s32 t);

void pp_race_clock_preset(s32 t)
{
    s32 neg = -t;
    framecount = neg;
    f32 k = tick_len;
    f32 clock = (f32)neg * k;
    race_clock = clock;
    s32 mode = game_mode;
    for (int i = 0; i < 6; i++) {
        Car *car = &cars[nb_idx(i, 6)];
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
    pp_race_clock_preset((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_clock_preset = { "race_clock_preset", 0x800E762Cu, "i", 'v', 32, pp_thunk_race_clock_preset, 'o' };
