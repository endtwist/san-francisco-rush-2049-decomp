/*
 * sndRand — MusyX: pseudo-random number.
 *
 * A linear congruential generator: the seed at snd_rand.seed is multiplied by
 * 0xA8351D63 and the result shifted right by 6 is returned as a u16.
 *
 * ROM: 0x8001E790 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"

u16 pp_sndRand(void);

u16 pp_sndRand(void)
{
    snd_rand.seed = snd_rand.seed * 2822053219u;
    return (u16)(snd_rand.seed >> 6);
}
