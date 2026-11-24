/*
 * pool_linked_list_init — builds a pool's free list.
 *
 * The pool header holds a doubly-linked flag, the node count, the node size, the node memory, the
 * active list and the free list. It clears the active list, sets the free list to the start of
 * the node memory, and chains the nodes through their first word so each one points to the next
 * and the last to NULL. The header is a PoolHdr (typed active and free pointers, `mem` the node
 * memory as bytes); a node is a PoolNode whose first member is the link. The node memory of the
 * game's pools is a table of records of many types, so the caller passes the node stride.
 *
 * ROM: 0x800B04D0 (128 bytes)
 */
#include <stddef.h>
#include "native/types.h"
#include "native/nat_pool.h"

void pp_pool_linked_list_init(PoolHdr *p, size_t node_stride)
{
    u8 *m = p->mem;
    s32 i;
    p->active = NULL;
    p->free = (PoolNode *)m;
    if (m != NULL) {
        for (i = 0; i < p->count - 1; i++)
            *(PoolNode **)(m + (size_t)i * node_stride) = (PoolNode *)(m + (size_t)(i + 1) * node_stride);
        *(PoolNode **)(m + (size_t)i * node_stride) = NULL;
    }
}
