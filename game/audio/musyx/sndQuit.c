/*
 * sndQuit — MusyX API: shuts the sound engine down.
 *
 * If the engine is running, calls pp_hwExit() and marks it inactive (snd_engine.initialized).
 *
 * ROM: 0x800109C0 (64 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void pp_sndQuit(void)
{
    if (snd_engine.initialized != 0) {
        pp_hwExit();
        snd_engine.initialized = 0;
    }
}
