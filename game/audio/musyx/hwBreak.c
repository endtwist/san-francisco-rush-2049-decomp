/*
 * hwBreak — MusyX hardware layer: stops a voice at once.
 *
 * If the voice (104-byte record, indexed by `index`) is active it is made
 * inactive and flagged release-pending. Does nothing for an inactive voice.
 *
 * ROM: 0x80014AF0 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hwBreak(s32 index);

void pp_hwBreak(s32 index)
{
    AudioState *voice = MX_VOICE(index);
    if (voice->active) {
        voice->active = 0;
        voice->changed = 1;
    }
}

PPRet pp_thunk_hwBreak(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwBreak((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hwBreak = { "hwBreak", 0x80014AF0u, "i", 'v', 32, pp_thunk_hwBreak, 'g' };
