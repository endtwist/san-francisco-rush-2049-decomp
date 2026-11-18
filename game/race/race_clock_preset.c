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
#include "state.h"

void pp_race_clock_preset(s32 t)
{
    s32 v0 = -t;
    pp_st_u32(0x80143FF4u, (u32)v0);
    f32 k = LD(g_tick_len);
    f32 f12 = (f32)v0 * k;
    pp_st_f32(0x801543CCu, f12);
    s32 mode = (s32)pp_ld_u32(0x8014A110u);
    u32 p;
    for (p = 0x8014A250u; p != 0x8014D280u; p += 0x808u) {
        f32 sc;
        if (mode != 2 || p == 0x8014A250u || (sc = pp_ld_f32(p + 0x718)) == 0.0f) {
            pp_st_u32(p + 0x710, (u32)v0);
            pp_st_f32(p + 0x714, f12);
            pp_st_f32(p + 0x718, k);
            continue;
        }
        f32 q = f12 / sc;
        pp_st_u32(p + 0x710, (u32)(q < 0.0f ? pp_cv_s32(q - 0.5f) : pp_cv_s32(q + 0.5f)));
        pp_st_f32(p + 0x714, f12);
    }
}

PPRet pp_thunk_race_clock_preset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_race_clock_preset((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_race_clock_preset = { "race_clock_preset", 0x800E762Cu, "i", 'v', 32, pp_thunk_race_clock_preset, 'o' };
