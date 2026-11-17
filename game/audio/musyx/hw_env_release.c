/*
 * hw_env_release — MusyX hardware layer: puts a voice's envelope into its
 * release phase.
 *
 * Sets the phase to 3, starts from the current level, aims for scale 0.0 and
 * takes the step count from the voice's release time (offset 40).
 *
 * ROM: 0x80011A3C (40 bytes)
 */
#include "pp_rt.h"

void pp_hw_env_release(u32 audio);

void pp_hw_env_release(u32 audio)
{
    {
        pp_st_u8(audio + 92 /*AudioState.state*/, 3);
        pp_st_u32(audio + 80 /*AudioState.step*/, 0);
        pp_st_f32(audio + 88 /*AudioState.saved_value*/, pp_ld_f32(audio + 76 /*AudioState.value*/));
        pp_st_f32(audio + 84 /*AudioState.scale*/, 0.0f);
        pp_st_u16(audio + 72 /*AudioState.count*/, pp_ld_u16(audio + 40 /*AudioState.release_count*/));
    }
}

PPRet pp_thunk_hw_env_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_release(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_env_release = { "hw_env_release", 0x80011A3Cu, "i", 'v', 32, pp_thunk_hw_env_release, 'g' };
