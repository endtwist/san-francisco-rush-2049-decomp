/*
 * synth_mcmd_pedal_select — SoundMacro command 0x44 (PEDAL_SELECT): adds a
 * source to the voice's sustain pedal input (offset 304).
 *
 * ROM: 0x800238C8 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_pedal_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pedal_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[6], command, 134217728);
    return 0;
}
