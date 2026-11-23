/*
 * synth_mcmd_end — SoundMacro command 0x00 (END): removes the voice from the
 * public id chains and frees it. Returns 1, which ends the voice's time
 * slice.
 *
 * ROM: 0x80021BC0 (48 bytes)
 */
#include "native/types.h"
void pp_vidRemoveVoiceReferences(VoiceState *state);
void pp_voiceFree(VoiceState *state);

u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command)
{
    (void)command;
    pp_vidRemoveVoiceReferences(state);
    pp_voiceFree(state);
    return 1;
}
