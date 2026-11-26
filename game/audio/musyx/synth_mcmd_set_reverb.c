/*
 * synth_mcmd_set_reverb — SoundMacro command 0x34: stores the voice's reverb
 * scale (reverb_scale) and offset (reverb_offset) from the command.
 *
 * ROM: 0x80023734 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"

u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command)
{
    (state->reverb_scale = (u8)(command->word0 >> 8));
    (state->reverb_offset = (u8)(command->word0 >> 16));
    return 0;
}
