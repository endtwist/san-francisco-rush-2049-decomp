/*
 * synth_mcmd_vol_select — SoundMacro command 0x40 (VOLUME_SELECT): adds a
 * source to the voice's volume input (offset 196).
 *
 * ROM: 0x80023818 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_vol_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_vol_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[0], command, 2097152);
    return 0;
}
