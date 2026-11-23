/*
 * synth_mcmd_split_vel — SoundMacro command 0x03 (SPLITVEL): if the voice's
 * velocity (top bits of its volume, offset 0x30) is at least the given
 * value, continues at a step of another macro.
 *
 * ROM: 0x80021CDC (128 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u8 *pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_vel(VoiceState *state, MacroCommand *command)
{
    {
        u8 *address;
        if ((state->volume30 >> 16) >= (u8)(command->word0 >> 8))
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
