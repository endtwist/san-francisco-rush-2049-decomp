/*
 * macSetExternalKeyoff — MusyX: keys off a macro voice from outside.
 *
 * Looks the voice up from the low byte of `id` (416-byte states at
 * 0x8004BEB8) and, if its identifier still matches, sets its key-off flag
 * (bit 8 of offset 0x24) and returns 0. Returns -1 for id 0xFFFFFFFF or a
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

PPRet pp_thunk_macSetExternalKeyoff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_macSetExternalKeyoff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_macSetExternalKeyoff = { "macSetExternalKeyoff", 0x80021700u, "i", 'i', 32, pp_thunk_macSetExternalKeyoff, 'g' };
