/*
 * sndSin — MusyX: sine of a 12-bit phase (4096 steps per cycle).
 *
 * Reads a 1024-entry quarter-wave table of s16 values (snd_sin_table),
 * mirroring and negating it for the other three quarters.
 *
 * ROM: 0x8001E7BC (168 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
#include "musyx.h"


s16 sndSin(u16 phase)
{
    phase = (u16)(phase & 4095);
    if (phase < 1024) {
        return ARRAY_AT(snd_sin_table, phase);
    }
    if (phase < 2048) {
        return ARRAY_AT(snd_sin_table, 1023 - (phase & 0x3FF));
    }
    if (phase < 3072) {
        return (s16)-ARRAY_AT(snd_sin_table, phase & 0x3FF);
    }
    return (s16)-ARRAY_AT(snd_sin_table, 1023 - (phase & 0x3FF));
}
