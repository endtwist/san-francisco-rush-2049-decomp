/*
 * hwSetPitch — MusyX hardware layer: sets a voice's pitch step (offset 4),
 * clamped to 0x2000.
 *
 * ROM: 0x80014A0C (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
#include "rom_calls.h"

void pp_hwSetPitch(s32 index, u16 rate);

void pp_hwSetPitch(s32 index, u16 rate)
{
    AudioState *voice = MX_VOICE(index);
    if (rate <= 8192) {
        voice->rate = rate;
    } else {
        voice->rate = 8192;
    }
}

PPRet pp_thunk_hwSetPitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hwSetPitch((s32)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwSetPitch = { "hwSetPitch", 0x80014A0Cu, "ii", 'v', 32, pp_thunk_hwSetPitch, 'g' };
