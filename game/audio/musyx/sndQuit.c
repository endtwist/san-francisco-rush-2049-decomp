/*
 * sndQuit — MusyX API: shuts the sound engine down.
 *
 * If the engine is running, calls pp_hwExit() and pp_s3dExit() and marks it
 * inactive (snd_engine.initialized).
 *
 * ROM: 0x800109C0 (64 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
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
