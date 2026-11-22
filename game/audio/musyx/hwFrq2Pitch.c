/*
 * hwFrq2Pitch — MusyX hardware layer: converts a sample rate to a voice
 * pitch step.
 *
 * Returns rate * 4096 / output rate (the output rate is the s32 at
 * synth.mixer_rate) as an unsigned Q12 value, so a sample played at the output
 * rate gives 0x1000.
 *
 * ROM: 0x80014D30 (208 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

u32 pp_hwFrq2Pitch(u32 rate);

u32 pp_hwFrq2Pitch(u32 rate)
{
    return pp_f2i_u32(((f32)rate * 4096.0f) / (f32)synth.mixer_rate);
}
