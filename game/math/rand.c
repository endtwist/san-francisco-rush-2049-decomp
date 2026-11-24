/*
 * rand — linear congruential random number generator.
 *
 * The state is seed.state: state = state * 1103515245 + 12345, and the result is
 * bits 16..30 of the new state (0..32767), as in the ANSI C sample rand.
 *
 * ROM: 0x8008B2B4 (48 bytes)
 */
#include "native/types.h"

s32 pp_rand(void);

s32 pp_rand(void)
{
    seed.state = (s32)((u32)seed.state * 1103515245u + 12345u);
    return ((u32)seed.state >> 16) & 32767;
}
