/*
 * synth_mcmd_reverb_select — SoundMacro command 0x46 (REVERB_SELECT): adds a
 * source to the voice's reverb input (offset 340).
 *
 * ROM: 0x80023920 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_reverb_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[8], command, 33554432);
    return 0;
}
