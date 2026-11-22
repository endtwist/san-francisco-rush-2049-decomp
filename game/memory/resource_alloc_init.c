/*
 * resource_alloc_init — allocates a locked block from the default heap.
 *
 * Calls heap_alloc on the default heap (heap 0) for arg0 bytes, then locks the
 * block with pp_heap_block_use_count_adjust(block, 0), and returns the payload address.
 * The second argument is ignored.
 *
 * ROM: 0x8010FC80 (64 bytes)
 * Native: no state of its own; the allocation and the lock stay registry calls (the payload address is an N64 address value).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
u32 pp_heap_alloc(Heap *heap, u32 size);
void pp_heap_block_use_count_adjust(u32 address, s32 decrement);

u32 pp_resource_alloc_init(s32 size, s32 unused);

/* resource_alloc_init @ 0x8010FC80: a block of `size` bytes from the default heap, locked; returns its payload address. */
u32 pp_resource_alloc_init(s32 size, s32 unused)
{
    u32 payload;

    (void)unused;
    payload = pp_heap_alloc(NULL, size);
    pp_heap_block_use_count_adjust(payload, 0);
    return payload;
}

PPRet pp_thunk_resource_alloc_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_resource_alloc_init((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_resource_alloc_init = { "resource_alloc_init", 0x8010FC80u, "ii", 'i', 32, pp_thunk_resource_alloc_init, 'g' };
