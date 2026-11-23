/*
 * synth_mcmd_untrap_event — SoundMacro command 0x29 (UNTRAP_EVENT): clears
 * the trap target (offsets 0x1C and 0x20).
 *
 * ROM: 0x80021F68 (28 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_untrap_event(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_untrap_event(VoiceState *state, MacroCommand *command)
{
    (void)command;
    state->trap20 = NULL;
    state->trap1C = NULL;
    return 0;
}
