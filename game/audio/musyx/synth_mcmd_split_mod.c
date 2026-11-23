/*
 * synth_mcmd_split_mod — SoundMacro command 0x0A (SPLITMOD): if the voice
 * has a MIDI channel and its modulation wheel (top 7 bits) is at least the
 * given value, continues at a step of another macro.
 *
 * ROM: 0x80021D5C (156 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u8 *pp_dataGetMacro(u16 key);
u16 pp_inpGetModulation(VoiceState *voice);

u8 pp_synth_mcmd_split_mod(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_mod(VoiceState *state, MacroCommand *command)
{
    {
        u8 *address;
        u8 modulation;
        if (state->channel != 255)
            {
                modulation = (u8)((u16)pp_inpGetModulation(state) >> 7);
                if (modulation >= (u8)(command->word0 >> 8))
                    {
                        if ((address = pp_dataGetMacro((u16)(command->word0 >> 16))) != NULL)
                            {
                                (state->command00 = address);
                                (state->current04 = address + (command->word1 & 65535) * 8u);
                            }
                    }
            }
        return 0;
    }
}
