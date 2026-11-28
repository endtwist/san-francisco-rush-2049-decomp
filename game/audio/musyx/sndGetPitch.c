/*
 * sndGetPitch — MusyX: computes a voice pitch step for a key.
 *
 * `encoded_value` packs the sample's root key in its top byte and its sample
 * rate in the low 24 bits (0xFFFFFFFF means key 64 at 22050 Hz). The rate is
 * scaled by a per-semitone ratio from snd_pitch_ratio (first half: key above
 * the root, second half: below), then converted to a Q12 step against the
 * output rate (the s32 at synth.mixer_rate), as hwFrq2Pitch() does.
 *
 * ROM: 0x8001E50C (380 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx.h"


u32 sndGetPitch(u8 note, u32 encoded_value)
{
    u8 reference;
    f32 factor;
    f32 value;
    if (encoded_value == 0xFFFFFFFFu) {
        encoded_value = 1073763874u;
    }
    reference = (u8)(encoded_value >> 24);
    if (reference != note) {
        if (reference < note) {
            factor = ARRAY_AT(snd_pitch_ratio, note - reference);
        } else {
            factor = ARRAY_AT(snd_pitch_ratio, 128 + (reference - note));
        }
        value = factor * (f32)(encoded_value & 0xFFFFFFu);
    } else {
        value = (f32)(encoded_value & 0xFFFFFFu);
    }
    return pp_f2i_u32((value * 4096.0f) / (f32)synth.mixer_rate);
}
