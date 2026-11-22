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
