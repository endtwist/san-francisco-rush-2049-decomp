/*
 * sndQuit — MusyX API: shuts the sound engine down.
 *
 * If the engine is running, calls pp_hwExit() and pp_s3dExit() and marks it
 * inactive (0x8002C630).
 *
 * ROM: 0x800109C0 (64 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwExit(void);
void pp_s3dExit(void);

void pp_sndQuit(void);

void pp_sndQuit(void)
{
    if (snd_engine.initialized != 0) {
        pp_hwExit();
        pp_s3dExit();
        snd_engine.initialized = 0;
    }
}

PPRet pp_thunk_sndQuit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndQuit();
    return r;
}
const PPPortInfo pp_info_sndQuit = { "sndQuit", 0x800109C0u, "", 'v', 32, pp_thunk_sndQuit, 'g' };
