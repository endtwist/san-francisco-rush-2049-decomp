/*
 * hw_lock_init — MusyX hardware layer: creates the engine lock.
 *
 * Makes the one-message queue hw_lock_queue and posts its single token, so the
 * first hwDisableIrq() or hwIRQEnterCritical() can take it.
 *
 * ROM: 0x80014550 (68 bytes)
 */
#include <string.h>
#include "native/types.h"
#include "musyx.h"
void service_queue_zero(struct OSMesgQueue *mq);   /* native/platform.c: a reset's record to zero */


OSMesgQueue hw_lock_queue;
static OSMesg hw_lock_token[1];
/* the entry's .bss clear on a reset (boot/boot_spine.c bsp_entry): the queue (original's 0x80038368) and its token slot (0x80038380) to zero */
void hw_lock_bss_clear(void)
{
    service_queue_zero(&hw_lock_queue);
    memset(hw_lock_token, 0, sizeof hw_lock_token);
}

void hw_lock_init(void)
{
    osCreateMesgQueue(&hw_lock_queue, hw_lock_token, 1);
    osSendMesg(&hw_lock_queue, NULL, OS_MESG_NOBLOCK);
}
