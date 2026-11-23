/*
 * synth_mcmd_goto — SoundMacro command 0x06 (GOTO): jumps to a step of
 * another macro.
 *
 * Saves the current macro and position (saved08 and saved0C) so a later STOP
 * can return, then continues at the given step of the macro with the given
 * id. If that macro does not exist the voice ends.
 *
 * ROM: 0x80021E74 (148 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u8 *pp_dataGetMacro(u16 key);
u8 pp_synth_mcmd_end(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_goto(VoiceState *state, MacroCommand *command)
{
    {
        u8 *address;
        if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != NULL)
            {
                (state->saved08 = state->command00);
                (state->saved0C = state->current04);
                (state->command00 = address);
                (state->current04 = address + (command->word1 & 65535) * 8u);
                return 0;
            }
        return (u8)pp_synth_mcmd_end(state, command);
    }
}
