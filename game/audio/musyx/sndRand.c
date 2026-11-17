/*
 * sndRand — MusyX: pseudo-random number.
 *
 * A linear congruential generator: the seed at 0x8002CC50 is multiplied by
 * 0xA8351D63 and the result shifted right by 6 is returned as a u16.
 *
 * ROM: 0x8001E790 (44 bytes)
 */
#include "pp_rt.h"

u16 pp_sndRand(void);

u16 pp_sndRand(void)
{
    {
        pp_st_u32(0x8002CC50u, pp_ld_u32(0x8002CC50u) * 2822053219u);
        return (u16)(pp_ld_u32(0x8002CC50u) >> 6);
    }
}

PPRet pp_thunk_sndRand(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_sndRand();
    return r;
}
const PPPortInfo pp_info_sndRand = { "sndRand", 0x8001E790u, "", 'i', 16, pp_thunk_sndRand, 'g' };
