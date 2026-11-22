/*
 * sndFXKeyOff — MusyX API: keys off a sound effect voice.
 *
 * When the engine is running, calls pp_synthSendKeyOff() under the engine lock
 * and returns its result; otherwise returns -1.
 *
 * ROM: 0x8001FE58 (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "rom_calls.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
s32 pp_synthSendKeyOff(u32 key);

s32 pp_sndFXKeyOff(u32 identifier);

s32 pp_sndFXKeyOff(u32 identifier)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        result = pp_synthSendKeyOff(identifier);
        pp_hwEnableIrq();
    }
    return result;
}

PPRet pp_thunk_sndFXKeyOff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sndFXKeyOff(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_sndFXKeyOff = { "sndFXKeyOff", 0x8001FE58u, "i", 'i', 32, pp_thunk_sndFXKeyOff, 'g' };
