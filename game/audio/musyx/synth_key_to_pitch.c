/*
 * synth_key_to_pitch — MusyX synth: converts a key to a 16.16 pitch step.
 *
 * The top part of `key` (bits 16 to 23) is the note, looked up with
 * sndGetPitch() against the voice's sample (offset 92); the low 16 bits are
 * a fraction that interpolates toward the pitch one semitone up
 * (sndPitchUpOne()).
 *
 * ROM: 0x8001A5D8 (128 bytes)
 */
#include "pp_rt.h"

u32 pp_synth_key_to_pitch(u32 state, u32 key);

u32 pp_synth_key_to_pitch(u32 state, u32 key)
{
    {
        u32 whole;
        u32 result;
        u32 fraction;
        whole = (u16)pp_call_i(0x8001E50Cu, "ii", "sndGetPitch", 2, pp_ai((u8)(key >> 16)), pp_ai(pp_ld_u32(state + 92 /*VoicePrefix.pitch5C*/)));
        result = whole << 16;
        fraction = key & 65535;
        if (fraction != 0)
            {
                result = result + ((u16)pp_call_i(0x8001E440u, "i", "sndPitchUpOne", 1, pp_ai((u16)whole)) - whole) * fraction;
            }
        return result;
    }
}

PPRet pp_thunk_synth_key_to_pitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_key_to_pitch(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_key_to_pitch = { "synth_key_to_pitch", 0x8001A5D8u, "ii", 'i', 32, pp_thunk_synth_key_to_pitch, 'g' };
