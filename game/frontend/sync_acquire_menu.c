/*
 * sync_acquire_menu — takes the audio task reply queue as a lock.
 *
 * Receives from the queue, blocking, and returns without releasing it.
 *
 * ROM: 0x8010FBB4 (44 bytes)
 */
#include "native/types.h"
#include "native/service_queues.h"

void pp_sync_acquire_menu(void)
{
    osRecvMesg(service_queue(SERVICE_QUEUE_AUDIO_REPLY), NULL, OS_MESG_BLOCK);      /* the menu lock: the audio task reply queue */
}
