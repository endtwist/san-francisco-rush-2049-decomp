/*
 * voiceIsLastStarted — MusyX synth: returns 1 if the voice is the last one
 * started on its (channel, set), from the tables at 0x80056160 and
 * 0x800561E0, otherwise 0.
 *
 * ROM: 0x80021764 (128 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

s32 pp_voiceIsLastStarted(VoiceState *voice);

s32 pp_voiceIsLastStarted(VoiceState *voice)
{
    u8 index;
    if (voice->identifier != 4294967295u && voice->midi_channel != 255) {
        index = (u8)voice->identifier;
        if (voice->midi_set == 255) {
            MX_CHECK(index, last_started);
            if (last_started[index].voice_index == index)
                return 1;
        } else {
            MX_CHECK(voice->midi_set * 16 + voice->midi_channel, last_started_sets);
            if (last_started_sets[voice->midi_set * 16 + voice->midi_channel] == index)
                return 1;
        }
    }
    return 0;
}

PPRet pp_thunk_voiceIsLastStarted(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_voiceIsLastStarted((VoiceState *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_voiceIsLastStarted = { "voiceIsLastStarted", 0x80021764u, "i", 'i', 32, pp_thunk_voiceIsLastStarted, 'g' };
