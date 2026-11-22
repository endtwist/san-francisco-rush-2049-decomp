/*
 * synth_mcmd_age_cnt_vel — SoundMacro command 0x39 (AGECNT_VEL): sets the
 * age counter (offset 0x28) to base + scale * velocity / 128 (velocity is
 * the voice's volume), limited to 60000.
 *
 * ROM: 0x800224B0 (100 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_age_cnt_vel(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_age_cnt_vel(VoiceState *state, MacroCommand *command)
{
    {
        u32 value;
        value = (u16)(command->word0 >> 16) + (((command->word1 & 65535) * (state->volume30 >> 16)) >> 7);
        if (value > 60000)
            {
                (state->age28 = 1966080000);
            }
        else
            {
                (state->age28 = value << 15);
            }
        return 0;
    }
}
