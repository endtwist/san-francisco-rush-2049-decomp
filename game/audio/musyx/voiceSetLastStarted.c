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
    if (voice->identifier != 4294967295u && voice->channel != 255) {
        index = voice->identifier;
        index = index & 255;
        if (voice->set == 255) {
            MX_CHECK(index, last_started);
            last_started[index].voice_index = (u8)index;
        } else {
            MX_CHECK(voice->set * 16 + voice->channel, last_started_sets);
            last_started_sets[voice->set * 16 + voice->channel] = (u8)index;
        }
    }
}
