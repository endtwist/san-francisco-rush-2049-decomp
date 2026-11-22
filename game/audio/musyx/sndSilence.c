/*
 * sndSilence — MusyX API: stops all sound.
 *
 * When the engine is running, under the engine lock: stops every sequence,
 * removes every 3D emitter and kills all voices with pp_synthKillAllVoices(0).
 *
 * ROM: 0x80020274 (80 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
void pp_seqKillAllInstances(void);
void pp_s3d_emitters_remove_all(void);
void pp_synthKillAllVoices(u8 preserve_external);

void pp_sndSilence(void);

void pp_sndSilence(void)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqKillAllInstances();
        pp_s3d_emitters_remove_all();
        pp_synthKillAllVoices(0);
        pp_hwEnableIrq();
    }
}
