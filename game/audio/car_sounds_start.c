/*
 * car_sounds_start — starts a car's engine sounds and resets its other sound
 * layers.
 *
 * Does nothing while the sound flag 0x8010FFC0 is clear or the car is disabled
 * (+1600). The car's sound set (0x80140420 + slot*84) takes the definition for
 * the car's category (0x8010FD80 + category*64). For each of its two engine
 * layers the layer state is reset and, when the definition has a sound object
 * for it, the sound starts: sound mode 2 (+1996) uses snd_start_cmd, any other
 * mode a positioned voice from voice_play_3d. The extra record, the wheel layer
 * (0x80140640) and, for slots below 4, the three layers at 0x801406C0, the
 * impact handles (0x80140AE0, 0x801407E0, 0x801407C0, set to -1) and the
 * impact state (impact_state_reset) are cleared. Finally the slot's ready byte
 * (0x8010FFC4) is set.
 *
 * ROM: 0x800D5E64 (584 bytes)
 */
#include "pp_rt.h"

void pp_car_sounds_start(u32 vehicle);

void pp_car_sounds_start(u32 vehicle)
{
    {
        s16 player = pp_ld_s16(vehicle + 1990 /*Vehicle2056.player*/);
        u32 ready;
        u32 state;
        u32 pair;
        s32 i;
        s32 object;
        if (!pp_ld_s8(0x8010FFC0u) || pp_ld_s8(vehicle + 1600 /*Vehicle2056.disabled*/))
            return;
        ready = 0x8010FFC4u + (u32)player * 1u;
        state = 0x80140420u + (u32)player * 84u;
        pp_st_u32(state + 0 /*Player84.definition*/, 0x8010FD80u + (u32)pp_ld_s8(vehicle + 12 /*Vehicle2056.category*/) * 64u);
        for (i = 0, pair = state + 4 /*Player84.pair*/; i < 2; i++, ({ u32 _o = pair; pair += 20u; _o; }))
            {
                pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(pair));
                object = pp_ld_s32(pp_ld_u32(state + 0 /*Player84.definition*/) + 0 /*Definitions64.item*/ + (u32)i * 32u + 0 /*Definition32.object*/);
                if (object != -1)
                    {
                        if (pp_ld_s8(vehicle + 1996 /*Vehicle2056.mode*/) == 2)
                            pp_st_s32(pair + 0 /*State20.handle*/, (s32)pp_call_i(0x800D5C90u, "iiiifff", "snd_start_cmd", 7, pp_ai((u32)object), pp_ai((u32)player), pp_ai(0), pp_ai(0), pp_af(0.0f), pp_af(0.0f), pp_af(0.0f)));
                        else
                            pp_st_s32(pair + 0 /*State20.handle*/, (s32)pp_call_i(0x800AED64u, "iiffffiiii", "voice_play_3d", 10, pp_ai(0x801141B0u), pp_ai(0x801141B0u), pp_af(4.0e2f), pp_af(0.0f), pp_af(1.0f), pp_af(0.0f), pp_ai((u32)object), pp_ai((u32)player), pp_ai(0), pp_ai(128)));
                    }
            }
        pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(state + 64 /*Player84.extra*/));
        pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(0x80140640u + (u32)player * 20u));
        if (player < 4)
            {
                pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(0x801406C0u + (u32)player * 60u + 0 /*States60.values*/ + 0 * 20u));
                pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(0x801406C0u + (u32)player * 60u + 0 /*States60.values*/ + 1 * 20u));
                pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(0x801406C0u + (u32)player * 60u + 0 /*States60.values*/ + 2 * 20u));
                pp_st_s32(0x80140AE0u + (u32)player * 4u, -1);
                pp_call_v(0x800D5BB0u, "i", "impact_state_reset", 1, pp_ai((u32)player));
                pp_st_s32(0x801407E0u + (u32)player * 4u, -1);
                pp_st_s32(0x801407C0u + (u32)player * 4u, -1);
            }
        pp_st_s8(ready, 1);
    }
}

PPRet pp_thunk_car_sounds_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_sounds_start(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_car_sounds_start = { "car_sounds_start", 0x800D5E64u, "i", 'v', 32, pp_thunk_car_sounds_start, 'g' };
