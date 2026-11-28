/*
 * mutex_ids.h -- the message-queue locks the game code takes around shared lists, as platform objects.
 *
 * Each lock is a one-slot OSMesgQueue holding one token while the lock is free: taking it is a blocking osRecvMesg, giving it back
 * a non-blocking osSendMesg. The ROM kept them at fixed addresses ( sound commands and event nodes, heap,
 * Controller Pak); native code names them by id. A lock is created on its first use when the code that creates it
 * (boot_gfx, heap_system_init, pak_lock) has not run through the typed path; mutex_create makes it again (the heap lock is
 * created once per heap system start). The queues are the host queues of host.c (heap_mutex, snd_mutex, si_mutex_queue, text_mutex), the same
 * objects the code that takes them through heap_mutex_take / snd_mutex_take / si_mutex_take uses (mutexes.c).
 */
#ifndef NATIVE_MUTEX_IDS_H
#define NATIVE_MUTEX_IDS_H

typedef enum MutexId {
    MUTEX_SOUND,     /* sound command and event list lock */
    MUTEX_HEAP,      /* game heap lock */
    MUTEX_PAK,       /* Controller Pak lock */
    MUTEX_FONT,      /* font mutex: the text display lock */
    MUTEX_INPUT,     /* controller state lock: pad_process, controller_poll, the input state clear */
    MUTEX_COUNT
} MutexId;

void mutex_create(MutexId id);   /* osCreateMesgQueue (one slot) and the token */
void mutex_take(MutexId id);     /* blocks until the token is there */
void mutex_give(MutexId id);     /* puts the token back */

#endif
