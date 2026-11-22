/*
 * sndMasterVolume — MusyX API: fades the master volume of the music group
 * (21) and/or the sound effect group (22).
 *
 * When the engine is running, calls synthVolume() under the engine lock with
 * the target volume and duration for each group whose flag (`first` for
 * music, `second` for effects) is non-zero.
 *
 * ROM: 0x80020494 (132 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
void pp_synthVolume(u8 volume, u16 time, u8 vGroup, u8 seqMode, u32 seqId);

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second);

void pp_sndMasterVolume(u8 channel, u16 duration, u8 first, u8 second)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        if (first)
            pp_synthVolume(channel, duration, 21, 0, 0);
        if (second)
            pp_synthVolume(channel, duration, 22, 0, 0);
        pp_hwEnableIrq();
    }
}

PPRet pp_thunk_sndMasterVolume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sndMasterVolume((u8)a[0].v.i, (u16)a[1].v.i, (u8)a[2].v.i, (u8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sndMasterVolume = { "sndMasterVolume", 0x80020494u, "iiii", 'v', 32, pp_thunk_sndMasterVolume, 'g' };
