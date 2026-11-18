/*
 * sndSilence — MusyX API: stops all sound.
 *
 * When the engine is running, under the engine lock: stops every sequence,
 * removes every 3D emitter and kills all voices with synthKillAllVoices(0).
 *
 * ROM: 0x80020274 (80 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_sndSilence(void);

void pp_sndSilence(void)
{
    {
        if (LD(snd_engine.initialized))
            {
                hwDisableIrq();
                seqKillAllInstances();
                s3d_emitters_remove_all();
                synthKillAllVoices(0);
                hwEnableIrq();
            }
    }
}

PPRet pp_thunk_sndSilence(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndSilence();
    return r;
}
const PPPortInfo pp_info_sndSilence = { "sndSilence", 0x80020274u, "", 'v', 32, pp_thunk_sndSilence, 'g' };
