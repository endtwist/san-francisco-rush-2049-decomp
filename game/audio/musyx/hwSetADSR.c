/*
 * hwSetADSR — MusyX hardware layer: loads a voice's envelope settings.
 *
 * `data` is four u16 values: attack time, decay time, sustain level (divided
 * by 4096 into a float) and release time. They go to the voice's initial_count,
 * decay_count, sustain and release_count.
 *
 * ROM: 0x800148F8 (196 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"

void pp_hwSetADSR(s32 index, const u16 *data);

/* data: the four 16-bit values of the envelope description (initial count, decay count, sustain in 1/4096, release count) */
void pp_hwSetADSR(s32 index, const u16 *data)
{
    AudioState *voice = MX_VOICE(index);
    voice->initial_count = data[0];
    voice->decay_count = data[1];
    voice->sustain = (f32)((f32)(u32)data[2] * (1.0 / 4096.0));
    voice->release_count = data[3];
}
