/*
 * synth_mcmd_add_priority — SoundMacro command 0x37 (ADD_PRIORITY): adds a
 * signed 16-bit value to the voice's priority, clamped to 0..255, and
 * applies it with voiceSetPriority().
 *
 * ROM: 0x80022514 (108 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
void pp_voiceSetPriority(VoiceState *state, u8 channel);

u8 pp_synth_mcmd_add_priority(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_add_priority(VoiceState *state, MacroCommand *command)
{
    {
        s32 delta;
        s32 value;
        delta = (s16)(command->word0 >> 16);
        value = (s16)(state->channel2E + delta);
        if (value < 0)
            {
                value = 0;
            }
        else
            {
                value = (s16)(value > 255 ? 255 : value);
            }
        pp_voiceSetPriority(state, (u8)value);
        return 0;
    }
}
