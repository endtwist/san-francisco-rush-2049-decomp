/*
 * rand — linear congruential random number generator.
 *
 * State is the signed word at 0x8011735C: state = state * 1103515245 + 12345, and the
 * result is bits 16..30 of the new state (0..32767), as in the ANSI C sample rand.
 *
 * ROM: 0x8008B2B4 (48 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_rand(void);

/* rand @ 0x8008B2B4 */
s32 pp_rand(void)
{
    {
        ST(g_seed, LD(g_seed) * 1103515245 + 12345);
        return (LD(g_seed) >> 16) & 32767;
    }
}
