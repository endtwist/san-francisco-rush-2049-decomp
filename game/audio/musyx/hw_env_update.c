/*
 * hw_env_update — MusyX hardware layer: steps a voice's ADSR envelope by one
 * subframe.
 *
 * The envelope position is a 16.16 step counter advanced by samples * 32000
 * / output rate (scaled to match). If the voice's key-held flag (offset 1)
 * is clear and it is not already releasing, it jumps to the release phase.
 * When the step counter passes the phase's step count the phase moves on:
 * attack (0) goes to decay (1, from 1.0 down to the sustain level), decay
 * goes to sustain (2, which holds the sustain level and returns), and
 * release (3) ends the voice: `active` is cleared and the level set to 0.
 * Otherwise the level is a linear interpolation between the phase's start
 * and target values.
 *
 * ROM: 0x80011A64 (440 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_hw_env_update(u32 audio, u16 samples, u32 active);

void pp_hw_env_update(u32 audio, u16 samples, u32 active)
{
    {
        u32 increment;
        f32 ratio;
        increment = pp_div_u32(samples * 32000u, LD(g_hw.ai_sample_rate)) << 11;
        if (pp_ld_u8(audio + 1 /*AudioState.held*/) == 0 && pp_ld_u8(audio + 92 /*AudioState.state*/) != 3)
            {
                pp_st_u8(audio + 92 /*AudioState.state*/, 3);
                pp_st_u32(audio + 80 /*AudioState.step*/, 0);
                pp_st_f32(audio + 88 /*AudioState.saved_value*/, pp_ld_f32(audio + 76 /*AudioState.value*/));
                pp_st_f32(audio + 84 /*AudioState.scale*/, 0.0f);
                pp_st_u16(audio + 72 /*AudioState.count*/, pp_ld_u16(audio + 40 /*AudioState.release_count*/));
            }
        else
            if ((pp_ld_u32(audio + 80 /*AudioState.step*/) >> 16) >= pp_ld_u16(audio + 72 /*AudioState.count*/))
                {
                    switch ((s32)pp_ld_u8(audio + 92 /*AudioState.state*/))
                        {
                            case 0:
                                pp_st_u8(audio + 92 /*AudioState.state*/, 1);
                            pp_st_u32(audio + 80 /*AudioState.step*/, 0);
                            pp_st_f32(audio + 88 /*AudioState.saved_value*/, 1.0f);
                            pp_st_f32(audio + 84 /*AudioState.scale*/, pp_ld_f32(audio + 36 /*AudioState.sustain*/));
                            pp_st_u16(audio + 72 /*AudioState.count*/, pp_ld_u16(audio + 34 /*AudioState.decay_count*/));
                            break;
                            case 1:
                                pp_st_u8(audio + 92 /*AudioState.state*/, 2);
                            pp_st_f32(audio + 88 /*AudioState.saved_value*/, pp_ld_f32(audio + 36 /*AudioState.sustain*/));
                            pp_st_f32(audio + 84 /*AudioState.scale*/, pp_ld_f32(audio + 36 /*AudioState.sustain*/));
                            pp_st_f32(audio + 76 /*AudioState.value*/, pp_ld_f32(audio + 36 /*AudioState.sustain*/));
                            return;
                            case 3:
                                pp_st_u8(active, 0);
                            pp_st_f32(audio + 76 /*AudioState.value*/, 0.0f);
                            return;
                        }
                }
        if (pp_ld_u16(audio + 72 /*AudioState.count*/) != 0)
            {
                ratio = (f32)pp_ld_u32(audio + 80 /*AudioState.step*/) / ((f32)(s32)pp_ld_u16(audio + 72 /*AudioState.count*/) * 65536.0f);
            }
        else
            {
                ratio = 1.0f;
            }
        pp_st_f32(audio + 76 /*AudioState.value*/, (pp_ld_f32(audio + 84 /*AudioState.scale*/) - pp_ld_f32(audio + 88 /*AudioState.saved_value*/)) * ratio + pp_ld_f32(audio + 88 /*AudioState.saved_value*/));
        pp_st_u32(audio + 80 /*AudioState.step*/, pp_ld_u32(audio + 80 /*AudioState.step*/) + increment);
    }
}

PPRet pp_thunk_hw_env_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_update(a[0].v.i, (u16)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_env_update = { "hw_env_update", 0x80011A64u, "iii", 'v', 32, pp_thunk_hw_env_update, 'g' };
