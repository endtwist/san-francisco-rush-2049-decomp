/*
 * synth_mcmd_set_flag_40000 — SoundMacro command 0x35: sets flag 0x40000 in
 * the voice's flag word (offset 0x24).
 *
 * ROM: 0x80023710 (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_set_flag_40000(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_set_flag_40000(VoiceState *state, MacroCommand *command)
{
    (void)command;
    state->flags |= 262144;
    return 0;
}
