/*
 * heap_free_locked — frees a heap block under the heap lock.
 *
 * Takes the lock, calls heap_free with tag 0 and releases the lock.
 *
 * ROM: 0x800960D4 (92 bytes)
 */
#include "native/types.h"
#include "native/nat_host.h"

void heap_free(void *payload, s32 tag);
void pp_heap_free_locked(void *payload);

void pp_heap_free_locked(void *payload)
{
    nat_heap_lock_take();
    heap_free(payload, 0);
    nat_heap_lock_give();
}
