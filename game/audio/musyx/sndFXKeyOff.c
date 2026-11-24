/*
 * sndFXKeyOff — MusyX API: keys off a sound effect voice.
 *
 * When the engine is running, calls pp_synthSendKeyOff() under the engine lock
 * and returns its result; otherwise returns -1.
 *
 * ROM: 0x8001FE58 (76 bytes)
 */
#include "native/types.h"
#include "musyx.h"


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
