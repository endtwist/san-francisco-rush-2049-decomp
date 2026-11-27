/*
 * resource_alloc_init — allocates a locked block from the default heap.
 *
 * Calls heap_alloc on the default heap (heap NULL) for `size` bytes, then locks the block with
 * heap_block_use_count_adjust(block, 0), and returns the payload. The second argument is
 * ignored.
 *
 * ROM: 0x8010FC80 (64 bytes)
 */
#include "native/types.h"
void *pp_heap_alloc(Heap *heap, u32 size);
void heap_block_use_count_adjust(void *payload, s32 decrement);

void *pp_resource_alloc_init(s32 size, s32 unused);

void *pp_resource_alloc_init(s32 size, s32 unused)
{
    void *payload;

    (void)unused;
    payload = pp_heap_alloc(NULL, size);
    heap_block_use_count_adjust(payload, 0);
    return payload;
}
