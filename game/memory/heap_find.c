/*
 * heap_find — returns the heap that contains an address.
 *
 * Walks the chain of heaps starting at the default heap pointer 0x801527C8
 * (next heap at +4) and returns the last heap whose range [first block (+8),
 * end (+16)) contains the address, or 0 if none does.
 *
 * ROM: 0x80095F8C (76 bytes)
 * Native: the heap chain is native Heap / Block objects (nat_heap.h); a heap is found by the N64 address range of its blocks, which stays an address value because the heap hands out N64 addresses.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"

Heap *pp_heap_find(u32 address);

/* The last heap on the chain (from the default heap) whose range [first block, end) holds `address`, or NULL. */
Heap *pp_heap_find(u32 address)
{
    Heap *found = NULL;
    Heap *heap;
    for (heap = nat_heap_default(); heap != NULL; heap = heap->next) {
        if (address >= nat_map_n64(heap->first) && address < heap->end)
            found = heap;
    }
    return found;
}

PPRet pp_thunk_heap_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_heap_n64(pp_heap_find(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_heap_find = { "heap_find", 0x80095F8Cu, "i", 'i', 32, pp_thunk_heap_find, 'g' };
