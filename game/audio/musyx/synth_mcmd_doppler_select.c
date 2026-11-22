/*
 * synth_mcmd_doppler_select — SoundMacro command 0x48 (DOPPLER_SELECT): adds
 * a source to the voice's doppler input (offset 268).
 *
 * ROM: 0x80023978 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "musyx_native.h"

void pp_synth_input_select(VoiceState *state, ControlInput *control, MacroCommand *command, u32 flag);
u8 pp_synth_mcmd_doppler_select(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_doppler_select(VoiceState *state, MacroCommand *command)
{
    pp_synth_input_select(state, &state->input[4], command, 536870912);
    return 0;
}
