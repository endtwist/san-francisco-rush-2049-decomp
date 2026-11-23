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

s32 pp_snd_voice_start(VoiceSlotView *voice, f32 volume, f32 pan);

/* Starts the effect of a voice slot (an element of the voice table, voice_slots_view) at the given volume and pan (-1.0 .. 1.0). */
s32 pp_snd_voice_start(VoiceSlotView *voice, f32 volume, f32 pan)
{
    voice->fx_handle = pp_sndFXStartEx(voice->effect_id, 255, 255);
    if (voice->fx_handle == -1)
        return 0;
    pp_snd_fx_volume(voice->fx_handle, (s32)(u8)pp_f2i_u32(volume * 127.0f));
    pp_snd_fx_panning(voice->fx_handle, (s32)(u8)pp_f2i_u32(((pan + 1.0f) * 0.5f) * 127.0f));
    voice->hold = 1;
    return 1;
}
