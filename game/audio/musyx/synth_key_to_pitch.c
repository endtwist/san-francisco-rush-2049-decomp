/*
 * synth_key_to_pitch — MusyX synth: converts a key to a 16.16 pitch step.
 *
 * The top part of `key` (bits 16 to 23) is the note, looked up with
 * sndGetPitch() against the voice's sample (sample_pitch); the low 16 bits are
 * a fraction that interpolates toward the pitch one semitone up
 * (pp_sndPitchUpOne()).
 *
 * ROM: 0x8001A5D8 (128 bytes)
 */
#include "native/types.h"
#include "musyx.h"


u32 pp_synth_key_to_pitch(VoiceState *state, u32 key)
{
    u32 whole;
    u32 result;
    u32 fraction;
    whole = (u16)pp_sndGetPitch((u8)(key >> 16), state->sample_pitch);
    result = whole << 16;
    fraction = key & 0xFFFF;
    if (fraction != 0) {
        result = result + ((u16)pp_sndPitchUpOne((u16)whole) - whole) * fraction;
    }
    return result;
}
