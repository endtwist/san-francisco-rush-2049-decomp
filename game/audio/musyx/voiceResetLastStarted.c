/*
 * voiceResetLastStarted — MusyX synth: clears the last-started entry of the
 * voice's (channel, set) if it points at this voice.
 *
 * ROM: 0x80021844 (136 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_voiceResetLastStarted(VoiceState *voice);

void pp_voiceResetLastStarted(VoiceState *voice)
{
    u8 index;
    if (voice->identifier != 4294967295u && voice->midi_channel != 255) {
        index = (u8)voice->identifier;
        if (voice->midi_set == 255) {
            MX_CHECK(index, last_started);
            if (last_started[index].voice_index == index)
                last_started[index].voice_index = 255;
        } else {
            MX_CHECK(voice->midi_set * 16 + voice->midi_channel, last_started_sets);
            if (last_started_sets[voice->midi_set * 16 + voice->midi_channel] == index)
                last_started_sets[voice->midi_set * 16 + voice->midi_channel] = 255;
        }
    }
}

PPRet pp_thunk_voiceResetLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_voiceResetLastStarted((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceResetLastStarted = { "voiceResetLastStarted", 0x80021844u, "i", 'v', 32, pp_thunk_voiceResetLastStarted, 'g' };
