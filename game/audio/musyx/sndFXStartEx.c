/*
 * sndFXStartEx — MusyX API: starts a sound effect.
 *
 * When the engine is running, calls synthFXStart under the engine lock
 * with the effect id, volume and pan (255 selects the effect's own default)
 * and returns the new voice id, or -1.
 *
 * ROM: 0x80020174 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hwDisableIrq(void);
void pp_hwEnableIrq(void);
u32 pp_synthFXStart(u16 identifier, u8 first, u8 second);

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value);

s32 pp_sndFXStartEx(u16 item, u8 channel, u8 value)
{
    s32 result;
    result = -1;
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        result = pp_synthFXStart(item, channel, value);
        pp_hwEnableIrq();
    }
    return result;
}
