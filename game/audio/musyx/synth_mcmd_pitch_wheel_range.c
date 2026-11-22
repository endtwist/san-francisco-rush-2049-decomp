/*
 * synth_mcmd_pitch_wheel_range — SoundMacro command 0x33 (PITCHWHEEL_R):
 * stores the pitch wheel range bytes of the voice (offsets 0x6A and 0x6B)
 * from the command.
 *
 * ROM: 0x800225DC (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pitch_wheel_range(VoiceState *state, MacroCommand *command)
{
    {
        (state->bend_range_down = (u8)(command->word0 >> 16));
        (state->bend_range_up = (u8)(command->word0 >> 8));
        return 0;
    }
}
