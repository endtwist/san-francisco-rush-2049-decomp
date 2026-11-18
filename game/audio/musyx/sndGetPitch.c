/*
 * sndGetPitch — MusyX: computes a voice pitch step for a key.
 *
 * `encoded_value` packs the sample's root key in its top byte and its sample
 * rate in the low 24 bits (0xFFFFFFFF means key 64 at 22050 Hz). The rate is
 * scaled by a per-semitone ratio from the tables at 0x8002C640 (key above
 * the root) or 0x8002C840 (below), then converted to a Q12 step against the
 * output rate (the s32 at 0x8004F800), as hwFrq2Pitch() does.
 *
 * ROM: 0x8001E50C (380 bytes)
 */
#include "pp_rt.h"
#include "state.h"

u32 pp_sndGetPitch(u8 note, u32 encoded_value);

u32 pp_sndGetPitch(u8 note, u32 encoded_value)
{
    {
        u8 reference;
        f32 factor;
        f32 value;
        if (encoded_value == 4294967295u)
            {
                encoded_value = 1073763874u;
            }
        reference = (u8)(encoded_value >> 24);
        if (reference != note)
            {
                if (reference < note)
                    {
                        factor = pp_ld_f32(0x8002C640u + (u32)(note - reference) * 4u);
                    }
                else
                    {
                        factor = pp_ld_f32(0x8002C840u + (u32)(reference - note) * 4u);
                    }
                value = factor * (f32)(encoded_value & 16777215u);
            }
        else
            {
                value = (f32)(encoded_value & 16777215u);
            }
        return pp_f2i_u32((value * 4096.0f) / (f32)LD(g_synth.mixer_rate));
    }
}

PPRet pp_thunk_sndGetPitch(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndGetPitch((u8)a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_sndGetPitch = { "sndGetPitch", 0x8001E50Cu, "ii", 'i', 32, pp_thunk_sndGetPitch, 'g' };
