/*
 * sndVolume — MusyX API: fades the volume of group `mode` to `channel` over
 * `duration` with synthVolume(), under the engine lock, if the engine is
 * running.
 *
 * ROM: 0x8002043C (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);

void pp_sndVolume(u8 channel, u16 duration, u8 mode);

void pp_sndVolume(u8 channel, u16 duration, u8 mode)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_synthVolume(channel, duration, mode, 0, 0);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndVolume((u8)a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_sndVolume = { "sndVolume", 0x8002043Cu, "iii", 'v', 32, pp_thunk_sndVolume, 'g' };
