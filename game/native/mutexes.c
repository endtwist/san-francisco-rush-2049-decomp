/* mutexes.c -- the locks of mutex_ids.h on the host queues of host.c: the heap lock (heap_mutex), the sound command lock
 * (snd_mutex) and the serial interface lock the Controller Pak, controllers and rumble share (si_mutex_queue). One queue per lock, so
 * code that takes a lock by id and code that takes it through heap_mutex_take / snd_mutex_take / si_mutex_take exclude each other. */
#include "native/host.h"
#include "native/mutex_ids.h"

void mutex_create(MutexId id)
{
    switch (id) {
    case MUTEX_HEAP:
        heap_mutex_create();
        break;
    case MUTEX_SOUND:
        snd_mutex_create();
        break;
    case MUTEX_PAK:
        si_mutex_queue_create();
        si_mutex_give();
        break;
    case MUTEX_FONT:
        (void)text_mutex();
        break;
    case MUTEX_INPUT:
        input_mutex_create();
        break;
    default:
        break;
    }
}

void mutex_take(MutexId id)
{
    switch (id) {
    case MUTEX_HEAP:
        heap_mutex_take();
        break;
    case MUTEX_SOUND:
        snd_mutex_take();
        break;
    case MUTEX_PAK:
        si_mutex_take();
        break;
    case MUTEX_FONT:
        text_mutex_take();
        break;
    case MUTEX_INPUT:
        input_mutex_take();
        break;
    default:
        break;
    }
}

void mutex_give(MutexId id)
{
    switch (id) {
    case MUTEX_HEAP:
        heap_mutex_give();
        break;
    case MUTEX_SOUND:
        snd_mutex_give();
        break;
    case MUTEX_PAK:
        si_mutex_give();
        break;
    case MUTEX_FONT:
        text_mutex_give();
        break;
    case MUTEX_INPUT:
        input_mutex_give();
        break;
    default:
        break;
    }
}
