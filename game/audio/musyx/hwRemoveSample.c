/*
 * hwRemoveSample — MusyX hardware layer: empty hook, called when a sample
 * loses its last reference. The N64 build has nothing to unload; the ROM
 * routine only spills its two arguments.
 *
 * ROM: 0x80014D08 (12 bytes)
 */
#include "pp_rt.h"

void pp_hwRemoveSample(u32 a0, u32 a1)
{
    /* sw a0,0(sp); sw a1,4(sp): spills both arguments to the caller's home slots */
    pp_st_u32(pp_sp + 0, a0);
    pp_st_u32(pp_sp + 4, a1);
}

PPRet pp_thunk_hwRemoveSample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_hwRemoveSample(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hwRemoveSample = { "hwRemoveSample", 0x80014D08u, "ii", 'v', 32, pp_thunk_hwRemoveSample, 'o' };
