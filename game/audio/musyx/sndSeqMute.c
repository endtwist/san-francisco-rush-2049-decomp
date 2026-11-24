/*
 * sndSeqMute — MusyX API: sets a sequence's track mask (seqMute) under the
 * engine lock, if the engine is running.
 *
 * ROM: 0x80019144 (80 bytes)
 */
#include "native/types.h"
#include "musyx.h"

void pp_sndSeqMute(u32 identifier, u32 first, u32 second)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqMute(identifier, first, second);
        pp_hwEnableIrq();
    }
}
