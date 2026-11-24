/*
 * sndSeqVolume — MusyX API: sets or fades a sequence's volume (seqVolume)
 * under the engine lock, if the engine is running.
 *
 * ROM: 0x80019370 (88 bytes)
 */
#include "native/types.h"
#include "musyx.h"

void pp_sndSeqVolume(u8 value, u16 duration, u32 identifier, u8 mode)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqVolume(value, duration, identifier, mode);
        pp_hwEnableIrq();
    }
}
