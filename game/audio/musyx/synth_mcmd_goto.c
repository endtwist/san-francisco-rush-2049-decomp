/*
 * synth_mcmd_goto — SoundMacro command 0x06 (GOTO): jumps to a step of
 * another macro.
 *
 * Saves the current macro and position (saved_macro_start and saved_macro_cursor) so a later STOP
 * can return, then continues at the given step of the macro with the given
 * id. If that macro does not exist the voice ends.
 *
 * ROM: 0x80021E74 (148 bytes)
 */
#include "native/types.h"
#include "musyx.h"

u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command)
{
    u8 *address;
    if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != NULL) {
        (state->saved_macro_start = state->macro_start);
        (state->saved_macro_cursor = state->macro_cursor);
        (state->macro_start = address);
        (state->macro_cursor = address + (command->word1 & 0xFFFF) * 8u);
        return 0;
    }
    return (u8)pp_synth_mcmd_end(state, command);
}
