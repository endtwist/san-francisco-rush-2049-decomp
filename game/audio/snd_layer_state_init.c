/*
 * snd_layer_state_init — resets a 20-byte sound layer state.
 *
 * Stores -1 in the first word (no sound handle) and -2.0f in the four floats
 * that follow (-2.0 means "unchanged" in sound parameter updates). The callers
 * are car_sounds_start for the engine and wheel layer states.
 *
 * ROM: 0x800D54BC (36 bytes)
 */
#include "pp_rt.h"

void pp_snd_layer_state_init(u32 arg0);

void pp_snd_layer_state_init(u32 arg0)
{
    {
        pp_st_s32(arg0 + 0 * 1u, -1);
        pp_st_f32(arg0 + 4 * 1u, -2.0f);
        pp_st_f32(arg0 + 8 * 1u, -2.0f);
        pp_st_f32(arg0 + 12 * 1u, -2.0f);
        pp_st_f32(arg0 + 16 * 1u, -2.0f);
    }
}

PPRet pp_thunk_snd_layer_state_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_layer_state_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_layer_state_init = { "snd_layer_state_init", 0x800D54BCu, "i", 'v', 32, pp_thunk_snd_layer_state_init, 'g' };
