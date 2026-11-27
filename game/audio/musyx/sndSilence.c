/*
 * sndSilence — MusyX API: stops all sound.
 *
 * When the engine is running, under the engine lock: stops every sequence,
 * removes every 3D emitter and kills all voices with synthKillAllVoices(0).
 *
 * ROM: 0x80020274 (80 bytes)
 */
#include "native/types.h"
#include "musyx.h"


void sndSilence(void)
{
    if (snd_engine.initialized) {
        hwDisableIrq();
        seqKillAllInstances();
        s3d_emitters_remove_all();
        synthKillAllVoices(0);
        hwEnableIrq();
    }
}
