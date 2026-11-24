/*
 * synth_mcmd_stop — SoundMacro command 0x01 (STOP): returns to the position
 * saved by GOTO (saved08 and saved0C) if the command asks for it and one
 * exists; otherwise ends the voice like END and returns 1.
 *
 * ROM: 0x80021BF0 (104 bytes)
 */
#include "native/types.h"
#include "musyx.h"


/* synth_mcmd_stop: ends the voice, or (with a nonzero second argument byte and a saved position) returns to the saved position */
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command)
{
    if (((command->word0 >> 8) & 0xFF) == 0 || state->saved08 == NULL)
        return pp_synth_mcmd_end(state, command);
    state->command00 = state->saved08;
    state->current04 = state->saved0C;
    return 0;
}
