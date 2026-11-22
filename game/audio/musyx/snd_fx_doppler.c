/*
 * snd_fx_doppler — MusyX API: sets a sound effect voice's 14-bit doppler
 * value (synth_fx_set_doppler) under the engine lock; returns -1 if the
 * engine is not running.
 *
 * ROM: 0x8001FFA0 (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synth_fx_set_doppler(u32 identifier, u16 value);

s32 pp_snd_fx_doppler(u32 identifier, u16 value);

s32 pp_snd_fx_doppler(u32 identifier, u16 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        result = pp_synth_fx_set_doppler(identifier, value);
        pp_hwEnableIrq();
    }
    return result;
}

PPRet pp_thunk_snd_fx_doppler(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_snd_fx_doppler(a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_snd_fx_doppler = { "snd_fx_doppler", 0x8001FFA0u, "ii", 'i', 32, pp_thunk_snd_fx_doppler, 'g' };
