/*
 * heap_free_locked_tail — frees a heap block under the heap lock.
 *
 * Takes the heap lock (a blocking receive on its queue), frees the block that
 * holds `address` with tag 0 (heap_free: poisons it and merges it with free
 * neighbours) and gives the lock back. Nothing is rendered. Same work as
 * heap_free_locked at 0x800960D4; this copy sits at the end of the render
 * overlay's code.
 *
 * ROM: 0x8010FCC0 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"

void heap_free(void *payload, s32 tag);
void heap_free_locked_tail(void *payload);

/* Frees the block that holds `payload` (tag 0) while holding the heap lock: take the lock, heap_free (which poisons the block and
 * merges it with free neighbours), give the lock back. */
void heap_free_locked_tail(void *payload)
{
    nat_heap_lock_take();
    heap_free(payload, 0);
    nat_heap_lock_give();
}

PPRet pp_thunk_heap_free_locked_tail(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    heap_free_locked_tail(nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_heap_free_locked_tail = { "heap_free_locked_tail", 0x8010FCC0u, "i", 'v', 32, pp_thunk_heap_free_locked_tail, 'g' };
