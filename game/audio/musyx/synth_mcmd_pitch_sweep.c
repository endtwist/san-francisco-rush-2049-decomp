/*
 * synth_mcmd_pitch_sweep — SoundMacro commands 0x1D and 0x1E (PITCHSWEEP1
 * and 2, selected by `index`).
 *
 * Sets up sweep `index`: the step count, and a per-step pitch change (a
 * signed value converted with pp_hwFrq2Pitch() and shifted left by 16). Then
 * waits like WAIT with a 0 argument.
 *
 * ROM: 0x8002300C (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
u32 pp_hwFrq2Pitch(u32 rate);
u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pitch_sweep(VoiceState *state, MacroCommand *command, s32 index);

/* synth_mcmd_pitch_sweep @ 0x8002300C: starts sweep `index` (0 or 1) of the voice: offset 0, `number` steps, per-step pitch delta; then waits (the command's first word is cleared first) */
u8 pp_synth_mcmd_pitch_sweep(VoiceState *state, MacroCommand *command, s32 index)
{
    s32 delta;
    state->words40[NAT_IDX(index, 2)] = 0;
    state->sweepNumber48[index] = (u8)(command->word0 >> 8);
    state->sweepCountB0[index] = state->sweepNumber48[index];
    delta = (s16)(command->word0 >> 16);
    if (delta >= 0)
        delta = (s32)pp_hwFrq2Pitch(delta);
    else
        delta = (s32)(0u - pp_hwFrq2Pitch(-delta));
    state->sweepAddition7C[index] = (u32)delta << 16;
    command->word0 = 0;
    return (u8)pp_synth_mcmd_wait(state, command);
}
