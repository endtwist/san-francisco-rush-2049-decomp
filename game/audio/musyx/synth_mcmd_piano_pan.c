/*
 * synth_mcmd_piano_pan — SoundMacro command 0x0B (PIANOPAN): sets the pan
 * from the note: a centre value plus (note - reference key) * signed scale /
 * 128, clamped to the pan range 0 to 0x7F0000.
 *
 * ROM: 0x80023190 (140 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_piano_pan(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_piano_pan(VoiceState *state, MacroCommand *command)
{
    {
        u32 parameter;
        s32 value;
        u32 gain;
        s32 limited;
        parameter = command->word0;
        value = (s32)(((u32)state->key << 16) - (((parameter >> 16) & 255) << 16));
        gain = (parameter >> 8) & 255;
        gain = (u32)(s8)gain;
        value = (s32)((u32)value * gain);
        value = value >> 7;
        value = value + ((u8)(parameter >> 24) << 16);
        if (value < 0)
            {
                value = 0;
            }
        else
            {
                limited = value;
                if (value > 8323072)
                    limited = 8323072;
                value = limited;
            }
        (state->panning38 = value);
        return 0;
    }
}
