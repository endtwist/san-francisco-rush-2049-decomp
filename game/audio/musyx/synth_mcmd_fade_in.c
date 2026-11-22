/*
 * synth_mcmd_fade_in — SoundMacro command 0x14 (FADE_IN): starts a volume
 * ramp from volume 0.
 *
 * ROM: 0x80023544 (32 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "../nat_frame.h"
#include "rom_calls.h"
u8 pp_synth_volume_ramp_start(VoiceState *state, MacroCommand *command, u32 start);

u8 pp_synth_mcmd_fade_in(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_fade_in(VoiceState *state, MacroCommand *command)
{
    return (u8)pp_synth_volume_ramp_start(state, command, 0);
}
