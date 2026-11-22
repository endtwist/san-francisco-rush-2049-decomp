/*
 * hwIRQLeaveCritical — MusyX hardware layer: leaves the audio frame critical
 * section.
 *
 * Sends the engine lock token back to the message queue at 0x80038368.
 *
 * ROM: 0x80014650 (44 bytes)
 */
#include "pp_rt.h"
#include "musyx_os.h"
#include "native/types.h"

void pp_hwIRQLeaveCritical(void)
{
    osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
}
