/*
 * pool_header_init — fills in a pool header and builds its free list.
 *
 * Stores `mem` as the node memory, `count` as the node count, `size` as the node size and `doubly`
 * as the doubly-linked flag, then calls pool_linked_list_init. The header is a PoolHdr (as in
 * pool_linked_list_init).
 *
 * ROM: 0x800B0550 (48 bytes)
 */
#include <stddef.h>
#include "native/types.h"
#include "native/nat_pool.h"

void pp_pool_header_init(PoolHdr *pool, u8 *mem, s32 size, s32 count, u8 doubly, size_t node_stride)
{
    pool->mem = mem;
    pool->count = count;
    pool->size = size;
    pool->doubly = doubly;
    pp_pool_linked_list_init(pool, node_stride);
}
