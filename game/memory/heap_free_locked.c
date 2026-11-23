/*
 * heap_free_locked — frees a heap block under the heap lock.
 *
 * Takes the lock (message queue 0x80152770), calls heap_free with tag 0 and
 * releases the lock. The file includes private copies of heap_find,
 * heap_block_find and heap_free (now heap_free.c).
 *
 * ROM: 0x800960D4 (92 bytes)
 * Native: the free is heap_free (heap_free.c: native Heap / Block objects) on the payload pointer, called directly; the lock is the host heap lock.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void heap_free(void *payload, s32 tag);
void pp_heap_free_locked(void *payload);

/* heap_free_locked @ 0x800960D4: heap_free(payload, 0) between taking and releasing the heap lock. */
void pp_heap_free_locked(void *payload)
{
    nat_heap_lock_take();
    heap_free(payload, 0);
    nat_heap_lock_give();
}

PPRet pp_thunk_heap_free_locked(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_heap_free_locked(nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_heap_free_locked = { "heap_free_locked", 0x800960D4u, "i", 'v', 32, pp_thunk_heap_free_locked, 'g' };
