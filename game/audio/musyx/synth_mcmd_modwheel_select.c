/*
 * synth_mcmd_modwheel_select — SoundMacro command 0x43 (MODWHEEL_SELECT):
 * adds a source to the voice's modulation wheel input (offset 286).
 *
 * ROM: 0x8002389C (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_modwheel_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_modwheel_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[5], command, 16777216);
    return 0;
}
