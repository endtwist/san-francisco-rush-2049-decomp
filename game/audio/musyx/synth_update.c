/*
 * synth_update — MusyX synth: runs one synth tick.
 *
 * When the mixer is configured (0x8004F808), works out the time step per
 * tick (0x8004BE90, from the subframe length and the output rate) and runs
 * synth_voices_update().
 *
 * ROM: 0x8001B154 (124 bytes)
 */
#include "pp_rt.h"

void pp_synth_update(void);

void pp_synth_update(void)
{
    {
        if (pp_ld_s32(0x8004F808u) != 0)
            {
                pp_st_u32(0x8004BE90u, (u32)pp_div_s32((s32)((u32)pp_ld_s32(0x8004F808u) * 32000u), pp_ld_s32(0x8004F800u)) << 3);
                pp_call_v(0x8001A658u, "", "synth_voices_update", 0);
            }
    }
}

PPRet pp_thunk_synth_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_update();
    return r;
}
const PPPortInfo pp_info_synth_update = { "synth_update", 0x8001B154u, "", 'v', 32, pp_thunk_synth_update, 'g' };
