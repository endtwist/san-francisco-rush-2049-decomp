/*
 * synth_mcmd_split_rnd — SoundMacro command 0x13 (SPLITRND): if a random
 * byte from pp_sndRand() is at least the given value, continues at a step of
 * another macro.
 *
 * ROM: 0x80021DF8 (124 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u16 pp_sndRand(void);
u8 *pp_dataGetMacro(u16 key);

u8 pp_synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_split_rnd(VoiceState *state, MacroCommand *command)
{
    {
        u8 *address;
        if ((u8)(u16)pp_sndRand() >= (u8)(command->word0 >> 8))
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
