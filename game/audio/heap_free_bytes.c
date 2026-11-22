/*
 * heap_free_bytes — returns the total free bytes of a heap.
 *
 * Under the heap lock (queue 0x80152770) it adds up the sizes (+12) of every
 * block of the heap whose used byte (+20) is 0 and returns the sum; an argument
 * of 0 selects the default heap at *0x801527C8. Nothing here concerns audio
 * output.
 *
 * ROM: 0x800BAF98 (148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_host.h"
#include "rom_calls.h"

u32 pp_heap_free_bytes(u32 heap);

u32 pp_heap_free_bytes(u32 heap)
{
    Heap *h = heap != 0 ? nat_heap_at(heap) : nat_heap_default();
    u32 sum = 0;

    nat_heap_lock_take();
    for (Block *block = h->first; block != NULL; block = block->next) {
        if (block->used == 0)
            sum += block->size;
    }
    nat_heap_lock_give();
    return sum;
}

PPRet pp_thunk_heap_free_bytes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_free_bytes(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_heap_free_bytes = { "heap_free_bytes", 0x800BAF98u, "i", 'i', 32, pp_thunk_heap_free_bytes, 'g' };
