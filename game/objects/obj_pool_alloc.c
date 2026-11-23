/*
 * obj_pool_alloc — takes a node from a pool's free list into its used list.
 *
 * The pool header holds the free list head and the used list head, and a flag
 * that says the used list is doubly linked. Returns NULL when the free list is
 * empty. Otherwise the node is pushed on the front of the used list (its first
 * link points to the old head; with its back link, +4, set when the pool is
 * doubly linked) and returned.
 *
 * ROM: 0x8008E3C0 (72 bytes)
 * Native: the pool is a PoolHdr (native/nat_pool.h) with pointer active and free, a node a PoolNode (prev, next); a caller whose pool header is a
 * model record with the member order of PoolHdr (EntityPool, SkidPool) passes it cast to PoolHdr. The nodes of the game's pools are records of
 * many types (the level objects, the effect nodes, ...) whose link words the model keeps as u32 members, so the thunk presents them as typed
 * shadows (nat_links.h), as pool_node_remove does.
 */
#include "native/nat_pool.h"

PoolNode *pp_obj_pool_alloc(PoolHdr *pool);

/* Pops the free head, links it in front of the used list (newest) and returns it. */
PoolNode *pp_obj_pool_alloc(PoolHdr *pool)
{
    PoolNode *node = pool->free;

    if (node != NULL) {
        pool->free = node->prev;
        node->prev = pool->active;
        if (pool->doubly) {
            node->next = NULL;
            if (pool->active != NULL)
                pool->active->next = node;
        }
        pool->active = node;
    }
    return node;
}
