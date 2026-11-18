/*
 * viDeadlinePassed — tells whether the frame deadline has passed.
 *
 * Returns 1 when the word at 0x8002EB9C minus the word at 0x8002EB64 is below 1, that is when the
 * current time has reached the deadline. Host copy of the byte-matched C for the routine at 0x800015BC.
 *
 * ROM: 0x800015BC  viDeadlinePassed
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_viDeadlinePassed(void);

/* viDeadlinePassed @ 0x800015BC */
s32 pp_viDeadlinePassed(void)
{
    {
        return LD(g_gViAccumTime) - LD(g_tick) < 1;
    }
}

PPRet pp_thunk_viDeadlinePassed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_viDeadlinePassed();
    return r;
}
const PPPortInfo pp_info_viDeadlinePassed = { "viDeadlinePassed", 0x800015BCu, "", 'i', 32, pp_thunk_viDeadlinePassed, 'g' };
