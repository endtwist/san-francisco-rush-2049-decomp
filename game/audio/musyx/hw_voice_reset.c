/*
 * hw_voice_reset — MusyX hardware layer: clears a voice record.
 *
 * Marks the voice inactive, stores `flags`, sets the pitch step to 4096 and
 * the key-held flag, and zeroes the two groups of four gain fields (offsets
 * 24 and 64).
 *
 * ROM: 0x80011C1C (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hw_voice_reset(u16 index, u16 flags);

void pp_hw_voice_reset(u16 index, u16 flags)
{
    AudioState *audio = MX_VOICE(index);
    audio->active = 0;
    audio->flags = flags;
    audio->rate = 4096;
    audio->held = 1;
    audio->fields18[0] = 0;
    audio->fields18[1] = 0;
    audio->fields18[2] = 0;
    audio->fields18[3] = 0;
    audio->value40 = 0;
    audio->value42 = 0;
    audio->value44 = 0;
    audio->value46 = 0;
}

PPRet pp_thunk_hw_voice_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_reset((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_reset = { "hw_voice_reset", 0x80011C1Cu, "ii", 'v', 32, pp_thunk_hw_voice_reset, 'g' };
