/*
 * synth_mcmd_porta_select — SoundMacro command 0x45 (PORTAMENTO_SELECT):
 * adds a source to the voice's portamento switch input (offset 322).
 *
 * ROM: 0x800238F4 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_porta_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_porta_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[7], command, 67108864);
    return 0;
}
