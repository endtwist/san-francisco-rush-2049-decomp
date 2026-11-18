/*
 * voiceSetLastStarted — MusyX synth: records the voice as the last one
 * started on its (channel, set).
 *
 * ROM: 0x800217E4 (96 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voiceSetLastStarted(VoiceState *voice);

void pp_voiceSetLastStarted(VoiceState *voice)
{
    u32 index;
    if (voice->identifier != 4294967295u && voice->midi_channel != 255) {
        index = voice->identifier;
        index = index & 255;
        if (voice->midi_set == 255) {
            MX_CHECK(index, last_started);
            last_started[index].voice_index = (u8)index;
        } else {
            MX_CHECK(voice->midi_set * 16 + voice->midi_channel, last_started_sets);
            last_started_sets[voice->midi_set * 16 + voice->midi_channel] = (u8)index;
        }
    }
}

PPRet pp_thunk_voiceSetLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceSetLastStarted((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceSetLastStarted = { "voiceSetLastStarted", 0x800217E4u, "i", 'v', 32, pp_thunk_voiceSetLastStarted, 'g' };
