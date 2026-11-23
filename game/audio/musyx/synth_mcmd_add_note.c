/*
 * synth_mcmd_add_note — SoundMacro command 0x18 (ADDNOTE): sets the note to
 * the current note (or, if the command's flag byte is non-zero, the original
 * note) plus a signed byte, clamped to 0..127, sets the detune, updates the
 * channel's last note if this is the last started voice, then waits like
 * WAIT with a 0 argument.
 *
 * ROM: 0x80022678 (292 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"
void pp_inpSetMidiLastNote(u8 channel, u8 set, u8 value);
s32 pp_voiceIsLastStarted(VoiceState *voice);
u8 pp_synth_mcmd_wait(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_add_note(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_add_note(VoiceState *state, MacroCommand *command)
{
    if ((u8)(command->word0 >> 24) == 0) {
        state->key = (u16)(state->key + (s8)(u8)(command->word0 >> 8));
    } else {
        state->key = (u16)(state->base_key + (s8)(u8)(command->word0 >> 8));
    }
    state->key = (u16)((s16)state->key < 0 ? 0 : (state->key > 127 ? 127 : (s32)state->key));
    state->cents = (s8)(command->word0 >> 16);
    if (pp_voiceIsLastStarted(state)) {
        pp_inpSetMidiLastNote(state->channel, state->set, (u8)state->key);
    }
    command->word0 = 4;
    return (u8)pp_synth_mcmd_wait(state, command);
}
