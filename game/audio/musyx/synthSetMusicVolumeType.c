/*
 * synthSetMusicVolumeType — MusyX: sets the type byte of fader group
 * `channel` (40-byte records from 0x8004F300) if the engine is running.
 *
 * ROM: 0x8001C19C (60 bytes)
 */
#include "pp_rt.h"
#include "state.h"

void pp_synthSetMusicVolumeType(u8 channel, u8 value);

void pp_synthSetMusicVolumeType(u8 channel, u8 value)
{
    {
        if (LD(snd_engine.initialized))
            ST(arr_8004F300, channel, type, value);
    }
}

PPRet pp_thunk_synthSetMusicVolumeType(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synthSetMusicVolumeType((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synthSetMusicVolumeType = { "synthSetMusicVolumeType", 0x8001C19Cu, "ii", 'v', 32, pp_thunk_synthSetMusicVolumeType, 'g' };
