/*
 * voiceIsLastStarted — MusyX synth: returns 1 if the voice is the last one
 * started on its (channel, set), from the tables at 0x80056160 and
 * 0x800561E0, otherwise 0.
 *
 * ROM: 0x80021764 (128 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_voiceIsLastStarted(u32 voice);

s32 pp_voiceIsLastStarted(u32 voice)
{
    {
        u8 index;
        if (pp_ld_u32(voice + 96 /*VoiceState.id60*/) != 4294967295u && pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) != 255)
            {
                index = (u8)pp_ld_u32(voice + 96 /*VoiceState.id60*/);
                if (pp_ld_u8(voice + 75 /*VoiceState.set4B*/) == 255)
                    {
                        if (LD(last_started, index, voice_index) == index)
                            return 1;
                    }
                else
                    {
                        if (pp_ld_u8(0x80056160u + pp_ld_u8(voice + 75 /*VoiceState.set4B*/) * 16u + pp_ld_u8(voice + 74 /*VoiceState.channel4A*/) * 1u) == index)
                            return 1;
                    }
            }
        return 0;
    }
}

PPRet pp_thunk_voiceIsLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voiceIsLastStarted(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_voiceIsLastStarted = { "voiceIsLastStarted", 0x80021764u, "i", 'i', 32, pp_thunk_voiceIsLastStarted, 'g' };
