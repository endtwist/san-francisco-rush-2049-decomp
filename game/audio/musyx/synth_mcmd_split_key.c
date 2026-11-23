/*
 * synth_mcmd_split_key — SoundMacro command 0x02 (SPLITKEY): if the voice's
 * note is at least the given key, continues at a step of another macro.
 *
 * ROM: 0x80021C58 (132 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u8 *pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_split_key(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_key(VoiceState *state, MacroCommand *command)
{
    {
        u8 *address;
        if (state->key >= (u8)(command->word0 >> 8))
            {
                if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != NULL)
                    {
                        (state->command00 = address);
                        (state->current04 = address + (command->word1 & 65535) * 8u);
                    }
            }
        return 0;
    }
}
