/*
 * sndSin — MusyX: sine of a 12-bit phase (4096 steps per cycle).
 *
 * Reads a 1024-entry quarter-wave table of s16 values (snd_sin_table),
 * mirroring and negating it for the other three quarters.
 *
 * ROM: 0x8001E7BC (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"

s16 pp_sndSin(u16 phase);

s16 pp_sndSin(u16 phase)
{
    phase = (u16)(phase & 4095);
    if (phase < 1024) {
        return NAT_AT(snd_sin_table, phase);
    }
    if (phase < 2048) {
        return NAT_AT(snd_sin_table, 1023 - (phase & 1023));
    }
    if (phase < 3072) {
        return (s16)-NAT_AT(snd_sin_table, phase & 1023);
    }
    return (s16)-NAT_AT(snd_sin_table, 1023 - (phase & 1023));
}
