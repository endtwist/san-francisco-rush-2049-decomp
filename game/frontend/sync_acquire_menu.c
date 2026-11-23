/*
 * sync_acquire_menu — takes the audio task reply queue as a lock.
 *
 * Calls osRecvMesg on the queue, blocking, and returns without releasing it.
 *
 * ROM: 0x8010FBB4 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_queues.h"

void pp_sync_acquire_menu(void);

void pp_sync_acquire_menu(void)
{
    {
        osRecvMesg(nat_queue(NAT_Q_AUDIO_REPLY), NULL, OS_MESG_BLOCK);      /* the menu lock: the audio task reply queue */
    }
}

PPRet pp_thunk_sync_acquire_menu(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sync_acquire_menu();
    return r;
}
const PPPortInfo pp_info_sync_acquire_menu = { "sync_acquire_menu", 0x8010FBB4u, "", 'v', 32, pp_thunk_sync_acquire_menu, 'g' };
