/*
 * snd_voice_start — starts the MusyX voice of a sound.
 *
 * `ipa_s0` is a 24-byte voice entry. It starts the sound whose u16 id is at +14
 * with sndFXStartEx (volume and pan arguments 255) and stores the voice handle
 * at +16; if that is -1 it returns 0. Otherwise it sets the voice volume to
 * volume * 127 and the panning to (pan + 1) * 0.5 * 127 (both as bytes), sets
 * the byte at +1 and returns 1.
 *
 * ROM: 0x80097AFC (412 bytes)
 */
#include "pp_rt.h"

s32 pp_snd_voice_start(u32 ipa_s0, f32 ipa_f20, f32 ipa_f22);

s32 pp_snd_voice_start(u32 ipa_s0, f32 ipa_f20, f32 ipa_f22)
{
    {
        if (pp_st_s32(ipa_s0 + 16 * 1u, (s32)pp_call_i(0x80020174u, "iii", "sndFXStartEx", 3, pp_ai(pp_ld_u16(ipa_s0 + 14 * 1u)), pp_ai(255), pp_ai(255))) == -1)
            {
                return 0;
            }
        (s32)pp_call_i(0x8001FEA4u, "ii", "snd_fx_volume", 2, pp_ai((u32)pp_ld_s32(ipa_s0 + 16 * 1u)), pp_ai((u32)(s32)(u8)pp_f2i_u32(ipa_f20 * 127.0f)));
        (s32)pp_call_i(0x8001FFF4u, "ii", "snd_fx_panning", 2, pp_ai((u32)pp_ld_s32(ipa_s0 + 16 * 1u)), pp_ai((u32)(s32)(u8)pp_f2i_u32(((ipa_f22 + 1.0f) * 0.5f) * 127.0f)));
        pp_st_s8(ipa_s0 + 1 * 1u, 1);
        return 1;
    }
}

PPRet pp_thunk_snd_voice_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_voice_start(a[0].v.i, a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_snd_voice_start = { "snd_voice_start", 0x80097AFCu, "iff", 'i', 32, pp_thunk_snd_voice_start, 'g' };
