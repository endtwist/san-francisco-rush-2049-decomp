/*
 * heap_alloc — allocates a block from a heap under the heap lock.
 *
 * Takes the heap lock (message queue 0x80152770), calls the first-fit allocator
 * heap_block_alloc with owner 0 and tag 0, releases the lock and returns the
 * payload address. A heap argument of 0 selects the default heap at 0x801527C8.
 * The file also held private copies of heap_resolve_arg (0x80097468, returns
 * the argument or the default heap) and heap_block_alloc (0x80097384).
 *
 * ROM: 0x80097470 (124 bytes)
 * ROM: none (C helper)  heap_resolve_arg
 *
 * Native: the heap is the Heap object at the address argument (NULL: the default heap, heap_resolve_arg); the first-fit walk and the
 * split of the block are nat_heap_alloc (game/native/nat_heap.c), made under the heap lock. The payload address is returned as the
 * game's allocator gives it (the blocks of the state model are fixed by address).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat_lock_ids.h"
#include "native/nat.h"

u32 pp_heap_alloc(Heap *heap, u32 size);

/* heap_alloc @ 0x80097470 */
u32 pp_heap_alloc(Heap *heap, u32 size)
{
    u32 payload;

    nat_lock_take(NAT_LOCK_HEAP);
    payload = nat_heap_alloc(heap, size);
    nat_lock_give(NAT_LOCK_HEAP);
    return payload;
}

PPRet pp_thunk_heap_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_alloc(a[0].v.i ? nat_obj_at(NAT_SID_Heap, a[0].v.i) : NULL, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc = { "heap_alloc", 0x80097470u, "ii", 'i', 32, pp_thunk_heap_alloc, 'g' };
