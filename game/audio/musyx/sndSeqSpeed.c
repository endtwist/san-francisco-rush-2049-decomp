/*
 * sndSeqSpeed — MusyX API: sets a sequence's speed (seqSpeed) under the
 * engine lock, if the engine is running.
 *
 * ROM: 0x80018FA4 (72 bytes)
 */
#include "native/types.h"
#include "musyx.h"

void pp_sndSeqSpeed(u32 identifier, u16 value)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqSpeed(identifier, value);
        pp_hwEnableIrq();
    }
}
