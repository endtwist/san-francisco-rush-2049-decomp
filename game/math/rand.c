/*
 * rand — linear congruential random number generator.
 *
 * State is the signed word at 0x8011735C: state = state * 1103515245 + 12345, and the
 * result is bits 16..30 of the new state (0..32767), as in the ANSI C sample rand.
 *
 * ROM: 0x8008B2B4 (48 bytes)
 */
#include "pp_rt.h"

s32 pp_rand(void);

/* rand @ 0x8008B2B4 */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

PPRet pp_thunk_rand(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_rand();
    return r;
}
const PPPortInfo pp_info_rand = { "rand", 0x8008B2B4u, "", 'i', 32, pp_thunk_rand, 'g' };
