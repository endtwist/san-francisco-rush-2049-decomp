/*
 * pak_lock — takes the Controller Pak lock.
 *
 * The lock is a one-slot message queue. On first use (siq_created clear) the queue is created and holds one message; pak_lock
 * then blocks until it receives that message. The release is a send to the same queue.
 *
 * ROM: 0x8008A704 (112 bytes)  pak_lock
 * ROM: 0x8008A6FC  pak_lock_init
 */
#include "native/nat_host.h"

void pp_pak_lock(void);

static void pp_pak_lock_init(void)
{
    siq_created = 1;
    nat_si_queue_create();
    nat_si_lock_give();
}

void pp_pak_lock(void)
{
    if (!siq_created) {
        pp_pak_lock_init();
    }
    nat_si_lock_take();
}
