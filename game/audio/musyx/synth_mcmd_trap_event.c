/*
 * synth_mcmd_trap_event — SoundMacro command 0x28 (TRAP_EVENT): stores a
 * trap target (macro and step, offsets 0x1C and 0x20) that macHandle jumps
 * to once the voice is keyed off. Does nothing if the macro does not exist.
 *
 * ROM: 0x80021F08 (96 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u8 *pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_trap_event(VoiceState *state, MacroCommand *command)
{
    {
        u8 *start;
        start = pp_dataGetMacro((u16)((command->word0 >> 16) & 65535));
        if (start != NULL)
            {
                (state->trap1C = start);
                (state->trap20 = start + (command->word1 & 65535) * 8u);
            }
        return 0;
    }
}
