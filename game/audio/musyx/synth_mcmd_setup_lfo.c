/*
 * synth_mcmd_setup_lfo — SoundMacro command 0x50 (SETUP_LFO): sets the
 * period of LFO `n` (12-byte records from offset 0x168 of the voice) from a
 * time in milliseconds, and restarts its phase if it was already running.
 *
 * ROM: 0x80022C58 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
void pp_sndConvertMs(u32 *time);

u8 pp_synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command);

/* synth_mcmd_setup_lfo @ 0x80022C58: sets the period (in ms, converted to 24.8 by sndConvertMs) of LFO `index` (0 or 1) of the voice; a running LFO restarts at phase 0 */
u8 pp_synth_mcmd_setup_lfo(VoiceState *state, MacroCommand *command)
{
    u8 index;
    u32 period;
    index = (u8)(command->word0 >> 8);
    period = (u16)(command->word0 >> 16);
    pp_sndConvertMs(&period);
    if (index == 0) {
        if (state->lfo_vj_period_16C != 0)
            state->lfo_vj_phase = 0;
        state->lfo_vj_period_16C = period;
    } else {
        NAT_IDX(index, 2);
        if (state->lfo_1_period != 0)
            state->lfo_1_phase = 0;
        state->lfo_1_period = period;
    }
    return 0;
}
