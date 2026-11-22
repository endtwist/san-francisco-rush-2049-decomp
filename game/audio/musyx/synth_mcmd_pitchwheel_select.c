/*
 * synth_mcmd_pitchwheel_select — SoundMacro command 0x42
 * (PITCHWHEEL_SELECT): adds a source to the voice's pitch wheel input
 * (offset 250).
 *
 * ROM: 0x80023870 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_pitchwheel_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pitchwheel_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[3], command, 8388608);
    return 0;
}
