/*
 * snd_reinit — MusyX: restarts the engine at a new rate.
 *
 * Like sndInit(), but uses hw_reinit() (no new AI thread) for the hardware
 * side before pp_snd_init_engine().
 *
 * ROM: 0x800108E0 (160 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
s32 pp_snd_init_engine(u32 frequency);
s32 pp_hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags);

s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags);

/* Reconfigures the sound engine: the voice count (at most 32), the limits for sequenced and external voices, then the hardware layer
 * (the frequency is read and updated by the callees) and, when that succeeds, the engine itself. */
s32 pp_snd_reinit(u32 frequency, u8 voices, u8 setting1, u8 setting2, u16 count, u32 flags)
{
    u32 rate = frequency;
    s32 result;
    snd_engine.initialized = 0;
    if (voices <= 32)
        snd_engine_8004FA18.voice_count = voices;
    else
        snd_engine_8004FA18.voice_count = 32;
    voice_pool.sequenced_limit = setting1;
    voice_pool.external_limit = setting2;
    result = pp_hw_reinit(&rate, snd_engine_8004FA18.voice_count, count, flags);
    if (result == 0)
        result = pp_snd_init_engine(rate);
    return result;
}
