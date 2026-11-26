/*
 * sndQuit — MusyX API: shuts the sound engine down.
 *
 * If the engine is running, calls hwExit() and marks it inactive (snd_engine.initialized).
 *
 * ROM: 0x800109C0 (64 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void sndQuit(void)
{
    if (snd_engine.initialized != 0) {
        hwExit();
        snd_engine.initialized = 0;
    }
}
