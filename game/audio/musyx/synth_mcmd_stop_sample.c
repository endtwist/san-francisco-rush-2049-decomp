/*
 * synth_mcmd_stop_sample — SoundMacro command 0x11 (STOPSAMPLE): stops the
 * voice's hardware voice with hw_voice_quick_release.
 *
 * ROM: 0x80022A40 (56 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_stop_sample(VoiceState *state, MacroCommand *command)
{
    (void)command;
    pp_hw_voice_quick_release(state->identifier & 0xFF, 1);
    return 0;
}
