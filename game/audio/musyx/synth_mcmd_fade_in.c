/*
 * synth_mcmd_fade_in — SoundMacro command 0x14 (FADE_IN): starts a volume
 * ramp from volume 0.
 *
 * ROM: 0x80023544 (32 bytes)
 */
#include "native/types.h"
#include "native/layout.h"
#include "musyx.h"


u8 synth_mcmd_fade_in(VoiceState *state, MacroCommand *command)
{
    return (u8)synth_volume_ramp_start(state, command, 0);
}
