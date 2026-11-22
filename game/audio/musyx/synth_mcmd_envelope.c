/*
 * synth_mcmd_envelope — SoundMacro command 0x0F (ENVELOPE): starts a volume
 * ramp from the voice's current volume.
 *
 * ROM: 0x80023520 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "../nat_frame.h"
#include "rom_calls.h"
u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_envelope(VoiceState *state, MacroCommand *command)
{
    return (u8)pp_synth_volume_ramp_start(state, command, state->volume30);
}
