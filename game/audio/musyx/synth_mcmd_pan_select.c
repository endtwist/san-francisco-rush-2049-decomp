/*
 * synth_mcmd_pan_select — SoundMacro command 0x41 (PANNING_SELECT): adds a
 * source to the voice's pan input (offset 214).
 *
 * ROM: 0x80023844 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_pan_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_pan_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[1], command, 4194304);
    return 0;
}
