/*
 * voiceResetLastStarted — MusyX synth: clears the last-started entry of the
 * voice's (channel, set) if it points at this voice.
 *
 * ROM: 0x80021844 (136 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_voiceResetLastStarted(u32 voice);

void pp_voiceResetLastStarted(u32 voice)
{
    {
        u8 index;
        if (pp_ld_u32(voice + 96 /*VoiceState.id60*/) != 4294967295u && pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) != 255)
            {
                index = (u8)pp_ld_u32(voice + 96 /*VoiceState.id60*/);
                if (pp_ld_u8(voice + 75 /*VoiceState.set4B*/) == 255)
                    {
                        if (LD(last_started, index, voice_index) == index)
                            {
                                ST(last_started, index, voice_index, 255);
                            }
                    }
                else
                    {
                        if (pp_ld_u8(0x80056160u + pp_ld_u8(voice + 75 /*VoiceState.set4B*/) * 16u + pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) * 1u) == index)
                            {
                                pp_st_u8(0x80056160u + pp_ld_u8(voice + 75 /*VoiceState.set4B*/) * 16u + pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) * 1u, 255);
                            }
                    }
            }
    }
}

PPRet pp_thunk_voiceResetLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceResetLastStarted(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceResetLastStarted = { "voiceResetLastStarted", 0x80021844u, "i", 'v', 32, pp_thunk_voiceResetLastStarted, 'g' };
