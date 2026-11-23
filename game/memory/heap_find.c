/*
 * heap_find — returns the heap that contains an address.
 *
 * Walks the chain of heaps starting at the default heap pointer 0x801527C8
 * (next heap at +4) and returns the last heap whose range [first block (+8),
 * end (+16)) contains the address, or 0 if none does.
 *
 * ROM: 0x80095F8C (76 bytes)
 * Native: the heap chain is native Heap / Block objects (nat_heap.h) and the argument is a payload pointer; the walk is nat_heap_find.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"
#include "native/nat.h"

Heap *pp_heap_find(const void *payload);

/* The last heap on the chain (from the default heap) whose range [first block, end) holds the payload, or NULL. */
Heap *pp_heap_find(const void *payload)
{
    return nat_heap_find(payload);
}

PPRet pp_thunk_heap_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = nat_heap_n64(pp_heap_find(nat_map_host(a[0].v.i)));
    return r;
}
const PPPortInfo pp_info_heap_find = { "heap_find", 0x80095F8Cu, "i", 'i', 32, pp_thunk_heap_find, 'g' };
