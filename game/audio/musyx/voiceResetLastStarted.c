/*
 * voiceResetLastStarted — MusyX synth: clears the last-started entry of the
 * voice's (channel, set) if it points at this voice.
 *
 * ROM: 0x80021844 (136 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "native/array_bounds.h"

void voiceResetLastStarted(VoiceState *voice);

void voiceResetLastStarted(VoiceState *voice)
{
    u8 index;
    if (voice->identifier != 0xFFFFFFFFu && voice->channel != 255) {
        index = (u8)voice->identifier;
        if (voice->set == 255) {
            if (ARRAY_AT(last_started, index).voice_index == index)
                ARRAY_AT(last_started, index).voice_index = 255;
        } else {
            if (ARRAY_AT(last_started_sets, voice->set * 16 + voice->channel) == index)
                ARRAY_AT(last_started_sets, voice->set * 16 + voice->channel) = 255;
        }
    }
}
