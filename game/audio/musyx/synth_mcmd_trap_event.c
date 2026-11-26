/*
 * synth_mcmd_trap_event — SoundMacro command 0x28 (TRAP_EVENT): stores a
 * trap target (macro and step, trap_macro and trap_cursor) that macHandle jumps
 * to once the voice is keyed off. Does nothing if the macro does not exist.
 *
 * ROM: 0x80021F08 (96 bytes)
 */
#include "native/types.h"
#include "musyx.h"

u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command)
{
    u8 *start;
    start = pp_dataGetMacro((u16)((command->word0 >> 16) & 0xFFFF));
    if (start != NULL) {
        (state->trap_macro = start);
        (state->trap_cursor = start + (command->word1 & 0xFFFF) * 8u);
    }
    return 0;
}
