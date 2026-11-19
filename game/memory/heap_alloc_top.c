/*
 * heap_alloc_top — allocates from the top (high-address end) of a heap.
 *
 * Like heap_alloc but scans backwards from the last block for the first free
 * block that is large enough, and takes the high end of it: the new used block
 * (owner 0, tag 0) is carved from the tail, leaving the rest free, unless less
 * than 64 bytes would remain, in which case the whole block is used. The size
 * is rounded up to 32 and the heap lock (0x80152770) is held. A heap argument
 * of 0 selects the default heap at 0x801527C8. Returns the payload address.
 *
 * ROM: 0x800CC3C0 (332 bytes)
 * ROM: none (C helper)  heap_or_default
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_heap.h"
#include "rom_calls.h"

u32 pp_heap_alloc_top(Heap *heap, u32 size);

/* heap_alloc_top @ 0x800CC3C0: the heap is the object at the address argument (NULL: the default heap, heap_or_default); the walk from
 * the last block and the carve from its high end are nat_heap_alloc_top (game/native/nat_heap.c), made under the heap lock */
u32 pp_heap_alloc_top(Heap *heap, u32 size)
{
    u32 payload;

    rom_osRecvMesg(0x80152770u, 0, 1);
    payload = nat_heap_alloc_top(heap, size);
    rom_osSendMesg(0x80152770u, 0, 0);
    return payload;
}

PPRet pp_thunk_heap_alloc_top(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_heap_alloc_top(a[0].v.i ? nat_obj_at(NAT_SID_Heap, a[0].v.i) : NULL, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_heap_alloc_top = { "heap_alloc_top", 0x800CC3C0u, "ii", 'i', 32, pp_thunk_heap_alloc_top, 'g' };
