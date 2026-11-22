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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
s32 pp_snd_fx_volume(u32 identifier, u8 value);
s32 pp_snd_fx_panning(u32 identifier, u8 value);
s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value);

s32 pp_snd_voice_start(rec57_t *voice, f32 volume, f32 pan);

/* Starts the effect of a voice slot (an element of the voice table, rec57) at the given volume and pan (-1.0 .. 1.0). */
s32 pp_snd_voice_start(rec57_t *voice, f32 volume, f32 pan)
{
    voice->unk_10 = pp_sndFXStartEx(voice->unk_E, 255, 255);
    if (voice->unk_10 == -1)
        return 0;
    pp_snd_fx_volume(voice->unk_10, (s32)(u8)pp_f2i_u32(volume * 127.0f));
    pp_snd_fx_panning(voice->unk_10, (s32)(u8)pp_f2i_u32(((pan + 1.0f) * 0.5f) * 127.0f));
    voice->unk_1 = 1;
    return 1;
}

PPRet pp_thunk_snd_voice_start(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_voice_start((rec57_t *)nat_ptr(a[0].v.i), a[1].v.f, a[2].v.f);
    return r;
}
const PPPortInfo pp_info_snd_voice_start = { "snd_voice_start", 0x80097AFCu, "iff", 'i', 32, pp_thunk_snd_voice_start, 'g' };
