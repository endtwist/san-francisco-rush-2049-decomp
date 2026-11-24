/*
 * rand_float_max — random float in [0, max).
 *
 * Returns rand() * max / 32768.
 *
 * ROM: 0x8008B2E4 (72 bytes)
 *
 * dc-direct: 0x8008B2B4=math/rand.c
 */
#include "native/types.h"

s32 pp_rand(void);
f32 pp_rand_float_max(f32 max);

f32 pp_rand_float_max(f32 max)
{
    return ((f32)(pp_rand() & 32767) * max) / 32768.0f;
}
