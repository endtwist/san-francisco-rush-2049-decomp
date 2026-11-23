/*
 * synth_mcmd_stop_sample — SoundMacro command 0x11 (STOPSAMPLE): stops the
 * voice's hardware voice with hw_voice_quick_release.
 *
 * ROM: 0x80022A40 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_hw_voice_quick_release(s32 index, u8 release);

u8 pp_synth_mcmd_stop_sample(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_stop_sample(VoiceState *state, MacroCommand *command)
{
    (void)command;
    pp_hw_voice_quick_release(state->identifier & 255, 1);
    return 0;
}
