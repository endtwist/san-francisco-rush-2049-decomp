/*
 * snd_voice_start — starts the MusyX voice of a sound.
 *
 * `voice` is a voice slot. It starts the effect named by the slot's effect_id with sndFXStartEx (volume and pan arguments 255) and stores the
 * voice handle in fx_handle; if that is -1 it returns 0. Otherwise it sets the voice volume to volume * 127 and the panning to
 * (pan + 1) * 0.5 * 127 (both as bytes), sets the slot's hold flag and returns 1.
 *
 * ROM: 0x80097AFC (412 bytes)
 */
#include "native/types.h"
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
