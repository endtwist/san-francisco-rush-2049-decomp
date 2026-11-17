/*
 * sndSilence — MusyX API: stops all sound.
 *
 * When the engine is running, under the engine lock: stops every sequence,
 * removes every 3D emitter and kills all voices with synthKillAllVoices(0).
 *
 * ROM: 0x80020274 (80 bytes)
 */
#include "pp_rt.h"

void pp_sndSilence(void);

void pp_sndSilence(void)
{
    {
        if (pp_ld_u8(0x8002C630u))
            {
                pp_call_v(0x80014594u, "", "hwDisableIrq", 0);
                pp_call_v(0x80018E6Cu, "", "seqKillAllInstances", 0);
                pp_call_v(0x8001D578u, "", "s3d_emitters_remove_all", 0);
                pp_call_v(0x8001FAE4u, "i", "synthKillAllVoices", 1, pp_ai(0));
                pp_call_v(0x800145DCu, "", "hwEnableIrq", 0);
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
