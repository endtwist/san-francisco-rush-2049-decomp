/*
 * synth_mcmd_set_priority — SoundMacro command 0x36 (SET_PRIORITY): sets the
 * voice's priority with voiceSetPriority.
 *
 * ROM: 0x80022580 (44 bytes)
 */
#include "native/types.h"
void pp_voiceSetPriority(VoiceState *state, u8 channel);

u8 pp_synth_mcmd_set_priority(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_priority(VoiceState *state, MacroCommand *command)
{
    {
        pp_voiceSetPriority(state, (u8)(command->word0 >> 8));
        return 0;
    }
}
