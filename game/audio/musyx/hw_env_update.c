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
#include "records.h"

void pp_hw_env_update(u32 audio, u16 samples, u32 active);

void pp_hw_env_update(u32 audio, u16 samples, u32 active)
{
    {
        u32 increment;
        f32 ratio;
        increment = pp_div_u32(samples * 32000u, LD(g_hw.ai_sample_rate)) << 11;
        if (LDR(heap_8010FC80_3328, audio, held) == 0 && LDR(heap_8010FC80_3328, audio, env_state) != 3)
            {
                STR(heap_8010FC80_3328, audio, env_state, 3);
                STR(heap_8010FC80_3328, audio, step, 0);
                STR(heap_8010FC80_3328, audio, saved_value, LDR(heap_8010FC80_3328, audio, value));
                STR(heap_8010FC80_3328, audio, scale, 0.0f);
                STR(heap_8010FC80_3328, audio, count, LDR(heap_8010FC80_3328, audio, release_count));
            }
        else
            if ((LDR(heap_8010FC80_3328, audio, step) >> 16) >= LDR(heap_8010FC80_3328, audio, count))
                {
                    switch ((s32)LDR(heap_8010FC80_3328, audio, env_state))
                        {
                            case 0:
                                STR(heap_8010FC80_3328, audio, env_state, 1);
                            STR(heap_8010FC80_3328, audio, step, 0);
                            STR(heap_8010FC80_3328, audio, saved_value, 1.0f);
                            STR(heap_8010FC80_3328, audio, scale, LDR(heap_8010FC80_3328, audio, sustain));
                            STR(heap_8010FC80_3328, audio, count, LDR(heap_8010FC80_3328, audio, decay_count));
                            break;
                            case 1:
                                STR(heap_8010FC80_3328, audio, env_state, 2);
                            STR(heap_8010FC80_3328, audio, saved_value, LDR(heap_8010FC80_3328, audio, sustain));
                            STR(heap_8010FC80_3328, audio, scale, LDR(heap_8010FC80_3328, audio, sustain));
                            STR(heap_8010FC80_3328, audio, value, LDR(heap_8010FC80_3328, audio, sustain));
                            return;
                            case 3:
                                pp_st_u8(active, 0);
                            STR(heap_8010FC80_3328, audio, value, 0.0f);
                            return;
                        }
                }
        if (LDR(heap_8010FC80_3328, audio, count) != 0)
            {
                ratio = (f32)LDR(heap_8010FC80_3328, audio, step) / ((f32)(s32)LDR(heap_8010FC80_3328, audio, count) * 65536.0f);
            }
        else
            {
                ratio = 1.0f;
            }
        STR(heap_8010FC80_3328, audio, value, (LDR(heap_8010FC80_3328, audio, scale) - LDR(heap_8010FC80_3328, audio, saved_value)) * ratio + LDR(heap_8010FC80_3328, audio, saved_value));
        STR(heap_8010FC80_3328, audio, step, LDR(heap_8010FC80_3328, audio, step) + increment);
    }
}

PPRet pp_thunk_hw_env_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_env_update(a[0].v.i, (u16)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_hw_env_update = { "hw_env_update", 0x80011A64u, "iii", 'v', 32, pp_thunk_hw_env_update, 'g' };
