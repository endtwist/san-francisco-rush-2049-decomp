/*
 * synth_mcmd_set_reverb — SoundMacro command 0x34: stores the voice's reverb
 * scale (offset 0x99) and offset (offset 0x9A) from the command.
 *
 * ROM: 0x80023734 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_reverb(VoiceState *state, MacroCommand *command)
{
    {
        (state->depth99 = (u8)(command->word0 >> 8));
        (state->flag9A = (u8)(command->word0 >> 16));
        return 0;
    }
}
