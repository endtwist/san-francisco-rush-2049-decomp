/*
 * voiceIsLastStarted — MusyX synth: returns 1 if the voice is the last one
 * started on its (channel, set), from last_started_sets and
 * last_started, otherwise 0.
 *
 * ROM: 0x80021764 (128 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"
#include "native/array_bounds.h"


s32 voiceIsLastStarted(VoiceState *voice)
{
    u8 index;
    if (voice->identifier != 0xFFFFFFFFu && voice->channel != 255) {
        index = (u8)voice->identifier;
        if (voice->set == 255) {
            if (ARRAY_AT(last_started, index).voice_index == index)
                return 1;
        } else {
            if (ARRAY_AT(last_started_sets, voice->set * 16 + voice->channel) == index)
                return 1;
        }
    }
    return 0;
}
