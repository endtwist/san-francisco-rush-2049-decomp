/*
 * sndFXKeyOff — MusyX API: keys off a sound effect voice.
 *
 * When the engine is running, calls synthSendKeyOff() under the engine lock
 * and returns its result; otherwise returns -1.
 *
 * ROM: 0x8001FE58 (76 bytes)
 */
#include "native/types.h"
#include "musyx.h"


s32 sndFXKeyOff(u32 identifier)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        hwDisableIrq();
        result = synthSendKeyOff(identifier);
        hwEnableIrq();
    }
    return result;
}
