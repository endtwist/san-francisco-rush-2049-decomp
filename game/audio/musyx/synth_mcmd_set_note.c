/*
 * synth_mcmd_set_note — SoundMacro command 0x19 (SETNOTE): sets the voice's
 * note (7 bits) and detune from the command, updates the channel's last note
 * if this is the last started voice, then waits like WAIT with a 0 argument.
 *
 * ROM: 0x800225FC (124 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_set_note(VoiceState *state, MacroCommand *command)
{
    state->key = (u16)((u8)(command->word0 >> 8) & 0x7F);
    state->cents = (s8)(command->word0 >> 16);
    if (pp_voiceIsLastStarted(state))
        pp_inpSetMidiLastNote(state->channel, state->set, (u8)state->key);
    command->word0 = 4;
    return (u8)pp_synth_mcmd_wait(state, command);
}
