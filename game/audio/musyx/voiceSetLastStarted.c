/*
 * voiceSetLastStarted — MusyX synth: records the voice as the last one
 * started on its (channel, set).
 *
 * ROM: 0x800217E4 (96 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_voiceSetLastStarted(u32 voice);

void pp_voiceSetLastStarted(u32 voice)
{
    {
        u32 index;
        if (pp_ld_u32(voice + 96 /*VoiceState.id60*/) != 4294967295u && pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) != 255)
            {
                index = pp_ld_u32(voice + 96 /*VoiceState.id60*/);
                index = index & 255;
                if (pp_ld_u8(voice + 75 /*VoiceState.set4B*/) == 255)
                    {
                        ST(last_started, index, voice_index, (u8)index);
                    }
                else
                    {
                        pp_st_u8(0x80056160u + pp_ld_u8(voice + 75 /*VoiceState.set4B*/) * 16u + pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) * 1u, (u8)index);
                    }
            }
    }
}

PPRet pp_thunk_voiceSetLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceSetLastStarted(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceSetLastStarted = { "voiceSetLastStarted", 0x800217E4u, "i", 'v', 32, pp_thunk_voiceSetLastStarted, 'g' };
