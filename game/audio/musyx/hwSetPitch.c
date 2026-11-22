/*
 * hwSetPitch — MusyX hardware layer: sets a voice's pitch step (offset 4),
 * clamped to 0x2000.
 *
 * ROM: 0x80014A0C (104 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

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
