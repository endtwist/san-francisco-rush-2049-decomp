/*
 * synth_mcmd_key_off — SoundMacro command 0x12 (KEYOFF): sets the voice's
 * release flag (0x80).
 *
 * ROM: 0x80022A78 (32 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_key_off(VoiceState *state, MacroCommand *command)
{
    (void)command;
    state->flags |= 0x80;
    return 0;
}
