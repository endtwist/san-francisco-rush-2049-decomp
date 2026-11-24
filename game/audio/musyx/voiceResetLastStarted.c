/*
 * voiceResetLastStarted — MusyX synth: clears the last-started entry of the
 * voice's (channel, set) if it points at this voice.
 *
 * ROM: 0x80021844 (136 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"

void pp_voiceResetLastStarted(VoiceState *voice);

void pp_voiceResetLastStarted(VoiceState *voice)
{
    u8 index;
    if (voice->identifier != 0xFFFFFFFFu && voice->channel != 255) {
        index = (u8)voice->identifier;
        if (voice->set == 255) {
            MX_CHECK(index, last_started);
            if (last_started[index].voice_index == index)
                last_started[index].voice_index = 255;
        } else {
            MX_CHECK(voice->set * 16 + voice->channel, last_started_sets);
            if (last_started_sets[voice->set * 16 + voice->channel] == index)
                last_started_sets[voice->set * 16 + voice->channel] = 255;
        }
    }
}
