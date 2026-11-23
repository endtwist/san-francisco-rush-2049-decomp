/*
 * sync_acquire_menu — takes the audio task reply queue as a lock.
 *
 * Calls osRecvMesg on the queue, blocking, and returns without releasing it.
 *
 * ROM: 0x8010FBB4 (44 bytes)
 */
#include "native/types.h"
#include "native/nat_queues.h"


void pp_sync_acquire_menu(void)
{
    {
        osRecvMesg(nat_queue(NAT_Q_AUDIO_REPLY), NULL, OS_MESG_BLOCK);      /* the menu lock: the audio task reply queue */
    }
}
