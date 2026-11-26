/*
 * synth_mcmd_untrap_event — SoundMacro command 0x29 (UNTRAP_EVENT): clears
 * the trap target (trap_macro and trap_cursor).
 *
 * ROM: 0x80021F68 (28 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u8 pp_synth_mcmd_untrap_event(VoiceState *state, MacroCommand *command)
{
    (void)command;
    state->trap_cursor = NULL;
    state->trap_macro = NULL;
    return 0;
}
