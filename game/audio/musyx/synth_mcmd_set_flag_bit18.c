/*
 * synth_mcmd_set_flag_bit18 — SoundMacro command 0x35: sets flag 0x40000 in
 * the voice's flag word (flags).
 *
 * ROM: 0x80023710 (36 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_set_flag_bit18(VoiceState *state, MacroCommand *command)
{
    (void)command;
    state->flags |= 0x40000;
    return 0;
}
