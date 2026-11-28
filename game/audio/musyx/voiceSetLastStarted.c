/*
 * voiceSetLastStarted — MusyX synth: records the voice as the last one
 * started on its (channel, set).
 *
 * ROM: 0x800217E4 (96 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


void voiceSetLastStarted(VoiceState *voice)
{
    u32 index;
    if (voice->identifier != 0xFFFFFFFFu && voice->channel != 255) {
        index = voice->identifier;
        index = index & 0xFF;
        if (voice->set == 255) {
            ARRAY_AT(last_started, index).voice_index = (u8)index;
        } else {
            ARRAY_AT(last_started_sets, voice->set * 16 + voice->channel) = (u8)index;
        }
    }
}
