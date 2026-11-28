/*
 * snd_looped.h -- the looped flag of a sound index (snd_play, snd_start_cmd, voice_play_3d).
 *
 * The original reads the byte at sound_looped_flags + index (228 entries) for whatever index it is given. Indices 0..227 are the
 * table. A negative index reads the bytes before it, the sound name strings of sound_name_text (1208 bytes just before the table, the
 * last byte of the pool is index -1): the lap banner of race.c posts 0x4F + laps_left, which a car that keeps lapping after the finish can
 * take below 0 (laps_left <= -80: sound ids -1 .. -49; sound_emitter_schedule skips -1). No caller passes an index of 228 or more, nor
 * one below -1208 (the voice lane's skip rows in tools/native/skips_allowed): that is a fault, not a read.
 */
#ifndef SND_LOOPED_H
#define SND_LOOPED_H
#include "native/types.h"
#include "native/array_bounds.h"

static inline s8 snd_looped_flag(u32 index)
{
    s32 i = (s32)index;

    if (index < sizeof sound_looped_flags)
        return (s8)sound_looped_flags[index];
    return (s8)ARRAY_AT(sound_name_text, (s32)sizeof sound_name_text + i);
}
#endif
