/*
 * nat_lock_ids.h -- the message-queue locks the game code takes around shared lists, as platform objects.
 *
 * Each lock is a one-slot OSMesgQueue holding one token while the lock is free: taking it is a blocking osRecvMesg, giving it back
 * a non-blocking osSendMesg. The ROM kept them at fixed addresses (0x80142728 sound commands and event nodes, 0x80152770 heap,
 * 0x801497D0 Controller Pak); native code names them by id. A lock is created on its first use when the code that creates it
 * (boot_gfx, heap_system_init, pak_lock) has not run through the typed path; nat_lock_create makes it again (the heap lock is
 * created once per heap system start). The queues are the host queues of nat_host.c (nat_heap_lock, nat_snd_lock, nat_si_queue, nat_text_lock), the same
 * objects the code that takes them through nat_heap_lock_take / nat_snd_lock_take / nat_si_lock_take uses (nat_locks.c).
 */
#ifndef NAT_LOCK_IDS_H
#define NAT_LOCK_IDS_H

typedef enum NatLockId {
    NAT_LOCK_SOUND,     /* sound command and event list lock (0x80142728) */
    NAT_LOCK_HEAP,      /* game heap lock (0x80152770) */
    NAT_LOCK_PAK,       /* Controller Pak lock (0x801497D0) */
    NAT_LOCK_FONT,      /* font mutex: the text display lock (0x801461D0) */
    NAT_LOCK_INPUT,     /* controller state lock: pad_process, controller_poll, the input state clear (0x801497A8) */
    NAT_LOCK_COUNT
} NatLockId;

void nat_lock_create(NatLockId id);   /* osCreateMesgQueue (one slot) and the token */
void nat_lock_take(NatLockId id);     /* blocks until the token is there */
void nat_lock_give(NatLockId id);     /* puts the token back */

#endif
