/*
 * synth_mcmd_vibrato — SoundMacro command 0x1C (VIBRATO): sets up the
 * voice's vibrato.
 *
 * Flag 0x8000 (scale by the modulation wheel) is set from the command, and
 * the period (in milliseconds or ticks) is stored in vibrato_period; a period
 * of 0 clears flag 0x4000 and switches vibrato off, otherwise it sets it.
 * The key and cent ranges from the command are normalised into
 * vibrato_depth_keys and vibrato_depth_cents and the starting phase (vibrato_phase) is 0 or half a period
 * depending on their signs.
 *
 * ROM: 0x80022A98 (448 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_sndConvertTicks(u32 *value, VoiceState *state);
void pp_sndConvertMs(u32 *time);

u8 pp_synth_mcmd_vibrato(VoiceState *state, MacroCommand *command);

/* The period (milliseconds or ticks) is converted in place by sndConvertMs / sndConvertTicks. */
u8 pp_synth_mcmd_vibrato(VoiceState *state, MacroCommand *command)
{
    s8 keyRange;
    s8 centRange;
    u32 period;
    if ((u8)(command->word0 >> 24) & 3)
        state->flags |= 32768;
    else
        state->flags &= (u32)~32768;
    period = (u16)(command->word1 >> 16);
    if ((u8)(command->word1 >> 8) & 1)
        pp_sndConvertMs(&period);
    else
        pp_sndConvertTicks(&period, state);
    if (period) {
        state->flags |= 16384;
        state->vibrato_period = period;
        keyRange = (s8)(command->word0 >> 8);
        centRange = (s8)(command->word0 >> 16);
        if (keyRange < 0) {
            if (centRange < 0)
                state->vibrato_depth_cents = (u8)-centRange;
            else
                state->vibrato_depth_cents = (u8)centRange;
            state->vibrato_depth_keys = (u8)-keyRange;
            state->vibrato_phase = pp_div_u32(state->vibrato_period, 2);
        } else {
            if (centRange < 0) {
                if (keyRange == 0) {
                    state->vibrato_depth_cents = (u8)-centRange;
                    state->vibrato_phase = pp_div_u32(state->vibrato_period, 2);
                } else {
                    --keyRange;
                    state->vibrato_depth_cents = (u8)(100 - centRange);
                    state->vibrato_phase = 0;
                }
            } else {
                state->vibrato_depth_cents = (u8)centRange;
                state->vibrato_phase = 0;
            }
            state->vibrato_depth_keys = (u8)keyRange;
        }
    } else {
        state->flags &= (u32)~16384;
    }
    return 0;
}
