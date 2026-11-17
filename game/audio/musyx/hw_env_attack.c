/*
 * hw_env_attack — MusyX hardware layer: puts a voice's envelope into its
 * attack phase.
 *
 * Sets the phase to 0 with the level at 0, target scale 1.0 and a step count
 * taken from the voice's attack time (offset 32).
 *
 * ROM: 0x80011A10 (44 bytes)
 */
#include "pp_rt.h"

void pp_hw_env_attack(u32 audio);

void pp_hw_env_attack(u32 audio)
{
    {
        pp_st_u8(audio + 92 /*AudioState.state*/, 0);
        pp_st_u32(audio + 80 /*AudioState.step*/, 0);
        pp_st_f32(audio + 88 /*AudioState.saved_value*/, 0.0f);
        pp_st_f32(audio + 76 /*AudioState.value*/, 0.0f);
        pp_st_u16(audio + 72 /*AudioState.count*/, pp_ld_u16(audio + 32 /*AudioState.initial_count*/));
        pp_st_f32(audio + 84 /*AudioState.scale*/, 1.0f);
    }
}

PPRet pp_thunk_hw_env_attack(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_attack(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_env_attack = { "hw_env_attack", 0x80011A10u, "i", 'v', 32, pp_thunk_hw_env_attack, 'g' };
