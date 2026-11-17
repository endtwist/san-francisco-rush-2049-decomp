/*
 * sndQuit — MusyX API: shuts the sound engine down.
 *
 * If the engine is running, calls hwExit() and s3dExit() and marks it
 * inactive (0x8002C630).
 *
 * ROM: 0x800109C0 (64 bytes)
 */
#include "pp_rt.h"

void pp_sndQuit(void);

void pp_sndQuit(void)
{
    {
        if (pp_ld_u8(0x8002C630u) != 0)
            {
                pp_call_v(0x800144F0u, "", "hwExit", 0);
                pp_call_v(0x8001E0D4u, "", "s3dExit", 0);
                pp_st_u8(0x8002C630u, 0);
            }
    }
}

PPRet pp_thunk_sndQuit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndQuit();
    return r;
}
const PPPortInfo pp_info_sndQuit = { "sndQuit", 0x800109C0u, "", 'v', 32, pp_thunk_sndQuit, 'g' };
