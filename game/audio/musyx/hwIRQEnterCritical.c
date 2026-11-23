/*
 * hwIRQEnterCritical — MusyX hardware layer: enters the audio frame critical
 * section.
 *
 * Blocks until it receives the engine lock token from the message queue at
 * hw_lock_queue. Unlike pp_hwDisableIrq() it does not nest and does not use the
 * counter.
 *
 * ROM: 0x80014624 (44 bytes)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "native/types.h"

void pp_hwIRQEnterCritical(void);

void pp_hwIRQEnterCritical(void)
{
    osRecvMesg(&hw_lock_queue, NULL, OS_MESG_BLOCK);
}
