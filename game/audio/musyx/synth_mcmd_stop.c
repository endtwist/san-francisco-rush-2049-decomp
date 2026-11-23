/*
 * synth_mcmd_stop — SoundMacro command 0x01 (STOP): returns to the position
 * saved by GOTO (offsets 8 and 0xC) if the command asks for it and one
 * exists; otherwise ends the voice like END and returns 1.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80021BC0 (48 bytes)  synth_mcmd_end
 * ROM: 0x80021BF0 (104 bytes)  synth_mcmd_stop
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "rom_calls.h"
void pp_vidRemoveVoiceReferences(VoiceState *state);
void pp_voiceFree(VoiceState *state);

static u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command);
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command);

/* SoundMacro command END: drops the voice's references and frees it */
static u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command)
{
    pp_vidRemoveVoiceReferences(state);
    pp_voiceFree(state);
    return 1;
}

/* synth_mcmd_stop @ 0x80021BF0: ends the voice, or (with a nonzero second argument byte and a saved position) returns to the saved position */
u8 pp_synth_mcmd_stop(VoiceState *state, MacroCommand *command)
{
    if (((command->word0 >> 8) & 255) == 0 || state->saved08 == NULL)
        return pp_synth_mcmd_end(state, command);
    state->command00 = state->saved08;
    state->current04 = state->saved0C;
    return 0;
}
