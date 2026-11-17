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

u8 pp_synth_mcmd_panning(u32 voice, u32 command);

u8 pp_synth_mcmd_panning(u32 voice, u32 command)
{
    {
        u32 time;
        s8 offset;
        pp_st_u32(voice + 36 /*VoiceState.flags24*/, pp_ld_u32(voice + 36 /*VoiceState.flags24*/) | 65536);
        time = (pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 16) & 65535;
        pp_st_u32(voice + 168 /*VoiceState.panTimeA8*/, time);
        pp_call_v(0x8001E930u, "i", "sndConvertMs", 1, pp_ai(voice + 168 /*VoiceState.panTimeA8*/));
        pp_st_u32(voice + 56 /*VoiceState.pan38*/, ((pp_ld_u32(command + 0 /*MacroCommand.word0*/) >> 8) & 255) << 16);
        offset = (s8)pp_ld_u32(command + 4 /*MacroCommand.word1*/);
        pp_st_u32(voice + 172 /*VoiceState.panTargetAC*/, ((u32)offset << 16) + pp_ld_u32(voice + 56 /*VoiceState.pan38*/));
        if (pp_ld_u32(voice + 168 /*VoiceState.panTimeA8*/) != 0)
            {
                pp_st_u32(voice + 60 /*VoiceState.panDelta3C*/, pp_div_u32((u32)offset << 16, time));
            }
        else
            {
                pp_st_u32(voice + 60 /*VoiceState.panDelta3C*/, (u32)offset << 16);
            }
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_panning(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_panning(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_panning = { "synth_mcmd_panning", 0x800230B0u, "ii", 'i', 8, pp_thunk_synth_mcmd_panning, 'g' };
