/*
 * sndSeqStop — MusyX API: stops a sequence (seqStop) under the engine lock,
 * if the engine is running.
 *
 * ROM: 0x80018E2C (64 bytes)
 */
#include "native/types.h"
#include "musyx_native.h"
#include "musyx.h"


void pp_sndSeqStop(u32 identifier)
{
    if (snd_engine.initialized) {
        pp_hwDisableIrq();
        pp_seqStop(identifier);
        pp_hwEnableIrq();
    }
}
