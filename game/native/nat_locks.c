/* nat_locks.c -- the locks of nat_lock_ids.h on the host queues of nat_host.c: the heap lock (nat_heap_lock), the sound command lock
 * (nat_snd_lock) and the serial interface lock the Controller Pak, controllers and rumble share (nat_si_queue). One queue per lock, so
 * code that takes a lock by id and code that takes it through nat_heap_lock_take / nat_snd_lock_take / nat_si_lock_take exclude each other. */
#include "native/nat_host.h"
#include "native/nat_lock_ids.h"

void nat_lock_create(NatLockId id)
{
    switch (id) {
    case NAT_LOCK_HEAP:
        nat_heap_lock_create();
        break;
    case NAT_LOCK_SOUND:
        nat_snd_lock_create();
        break;
    case NAT_LOCK_PAK:
        nat_si_queue_create();
        nat_si_lock_give();
        break;
    case NAT_LOCK_FONT:
        (void)nat_text_lock();
        break;
    case NAT_LOCK_INPUT:
        nat_input_lock_create();
        break;
    default:
        break;
    }
}

void nat_lock_take(NatLockId id)
{
    switch (id) {
    case NAT_LOCK_HEAP:
        nat_heap_lock_take();
        break;
    case NAT_LOCK_SOUND:
        nat_snd_lock_take();
        break;
    case NAT_LOCK_PAK:
        nat_si_lock_take();
        break;
    case NAT_LOCK_FONT:
        nat_text_lock_take();
        break;
    case NAT_LOCK_INPUT:
        nat_input_lock_take();
        break;
    default:
        break;
    }
}

void nat_lock_give(NatLockId id)
{
    switch (id) {
    case NAT_LOCK_HEAP:
        nat_heap_lock_give();
        break;
    case NAT_LOCK_SOUND:
        nat_snd_lock_give();
        break;
    case NAT_LOCK_PAK:
        nat_si_lock_give();
        break;
    case NAT_LOCK_FONT:
        nat_text_lock_give();
        break;
    case NAT_LOCK_INPUT:
        nat_input_lock_give();
        break;
    default:
        break;
    }
}
