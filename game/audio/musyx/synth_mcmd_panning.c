/*
 * synth_mcmd_panning — SoundMacro command 0x0E (PANNING): ramps the voice's
 * pan.
 *
 * Sets flag 0x10000, takes the start pan from the command, and ramps it by a
 * signed offset over the given time in milliseconds (target at offset 0xAC,
 * step at 0x3C).
 *
 * ROM: 0x800230B0 (224 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
void pp_sndConvertMs(u32 *time);

u8 pp_synth_mcmd_panning(VoiceState *voice, MacroCommand *command);

u8 pp_synth_mcmd_panning(VoiceState *voice, MacroCommand *command)
{
    {
        u32 time;
        s8 offset;
        (voice->flags = voice->flags | 65536);
        time = (command->word0 >> 16) & 65535;
        (voice->pan_ramp_time = time);
        pp_sndConvertMs(&voice->pan_ramp_time);
        (voice->panning38 = ((command->word0 >> 8) & 255) << 16);
        offset = (s8)command->word1;
        (voice->pan_target = ((u32)offset << 16) + voice->panning38);
        if (voice->pan_ramp_time != 0)
            {
                (voice->panDelta3C = pp_div_u32((u32)offset << 16, time));
            }
        else
            {
                (voice->panDelta3C = (u32)offset << 16);
            }
        return 0;
    }
}
