/*
 * hw_lock_init — MusyX hardware layer: creates the engine lock.
 *
 * Makes the one-message queue hw_lock_queue and posts its single token, so the
 * first pp_hwDisableIrq() or pp_hwIRQEnterCritical() can take it.
 *
 * ROM: 0x80014550 (68 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
void pp_hwDisableIrq(void);
void pp_hwIRQEnterCritical(void);

void pp_hw_lock_init(void);

OSMesgQueue hw_lock_queue;
static OSMesg hw_lock_token[1];

void pp_hw_lock_init(void)
{
    osCreateMesgQueue(&hw_lock_queue, hw_lock_token, 1);
    osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
}
