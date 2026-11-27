/*
 * sndSeqSpeed — MusyX API: sets a sequence's speed (seqSpeed) under the
 * engine lock, if the engine is running.
 *
 * ROM: 0x80018FA4 (72 bytes)
 */
#include "native/types.h"
#include "musyx.h"

void sndSeqSpeed(u32 identifier, u16 value)
{
    if (snd_engine.initialized) {
        hwDisableIrq();
        seqSpeed(identifier, value);
        hwEnableIrq();
    }
}
