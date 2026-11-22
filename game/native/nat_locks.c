/* nat_locks.c -- the lock queues of nat_locks.h on the platform's message queues. */
#include <stddef.h>
#include "native/nat_platform.h"
#include "native/nat_locks.h"

typedef struct NatLock {
    OSMesgQueue queue;
    OSMesg slot[1];
    int created;
} NatLock;

static NatLock locks[NAT_LOCK_COUNT];

void nat_lock_create(NatLockId id)
{
    NatLock *lock = &locks[id];

    osCreateMesgQueue(&lock->queue, lock->slot, 1);
    osSendMesg(&lock->queue, NULL, OS_MESG_NOBLOCK);
    lock->created = 1;
}

void nat_lock_take(NatLockId id)
{
    OSMesg message;

    if (!locks[id].created)
        nat_lock_create(id);
    osRecvMesg(&locks[id].queue, &message, OS_MESG_BLOCK);
}

void nat_lock_give(NatLockId id)
{
    osSendMesg(&locks[id].queue, NULL, OS_MESG_NOBLOCK);
}
