/*
 * sndInit — MusyX: starts the sound engine.
 *
 * Marks the engine inactive (snd_engine.initialized), stores the voice count (limited to
 * 32, snd_voice_config.voice_count) and the two settings (voice_pool.sequenced_limit, voice_pool.external_limit), then
 * starts the hardware layer with hwInit(); if that returns 0 it finishes
 * with pp_snd_init_engine(). `frequency` is passed by address and may be
 * changed to the rate the hardware really runs at. Returns the result.
 *
 * ROM: 0x80010840 (160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "musyx_native.h"
s32 pp_snd_init_engine(u32 frequency);
s32 pp_hwInit(u32 *frequency, u16 count, u16 size, u32 flags);

s32 pp_sndInit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

s32 pp_sndInit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
{
    u32 rate = frequency;
    s32 result;
    snd_engine.initialized = 0;
    if (voices <= 32) {
        snd_voice_config.voice_count = voices;
    } else {
        snd_voice_config.voice_count = 32;
    }
    voice_pool.sequenced_limit = setting1;
    voice_pool.external_limit = setting2;
    result = pp_hwInit(&rate, snd_voice_config.voice_count, count, flags);
    if (result == 0) {
        result = pp_snd_init_engine(rate);
    }
    return result;
}
