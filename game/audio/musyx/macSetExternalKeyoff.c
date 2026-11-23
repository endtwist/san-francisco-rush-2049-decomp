/*
 * macSetExternalKeyoff — MusyX: keys off a macro voice from outside.
 *
 * Looks the voice up from the low byte of `id` (synth_voice_table) and, if
 * its identifier still matches, sets its key-off flag (flag bit 8) and
 * returns 0. Returns -1 for id 0xFFFFFFFF or a
 * stale id.
 *
 * ROM: 0x80021700 (100 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

s32 pp_macSetExternalKeyoff(u32 id);

s32 pp_macSetExternalKeyoff(u32 id)
{
    VoiceState *voice;
    if (id != 4294967295u) {
        MX_CHECK(id & 255, synth_voice_table);
        voice = &synth_voice_table[id & 255];
        if (voice->identifier == id) {
            voice->flags = voice->flags | 8;
            return 0;
        }
    }
    return -1;
}
