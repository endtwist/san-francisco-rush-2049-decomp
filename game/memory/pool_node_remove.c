/*
 * pool_node_remove — returns a node to its pool's free list.
 *
 * Nodes are linked backwards through their first link (prev) and, for a doubly-linked pool, forwards
 * through the second (next); the active list pointer of the pool refers to the last node. The node
 * is unlinked from the active list (a singly-linked pool is scanned from the active pointer), then
 * pushed on the free list. A null node is ignored. The pool is a PoolHdr (native/nat_pool.h) with
 * pointer active and free, a node a PoolNode (prev, next). The nodes of the game's pools are
 * records of many types (the level objects, the effect nodes, ...).
 *
 * ROM: 0x800AFA84 (164 bytes)
 */
#include "native/types.h"
#include "native/nat_pool.h"

/* Unlinks `node` from the pool's active chain and pushes it on the free chain (node->prev = old free head, free = node). */
void pp_pool_node_remove(PoolHdr *pool, PoolNode *node)
{
    PoolNode *cur;
    PoolNode *prev;
    if (node == NULL)
        return;
    if (pool->doubly) {
        if (node->prev != NULL)
            node->prev->next = node->next;
        cur = node->next;
        if (cur != NULL)
            cur->prev = node->prev;
        else
            pool->active = node->prev;
    } else {
        cur = pool->active;
        prev = NULL;
        while (cur != NULL) {
            if (node == cur) {
                if (prev != NULL)
                    prev->prev = node->prev;
                else
                    pool->active = node->prev;
                break;
            }
            prev = cur;
            cur = cur->prev;
        }
    }
    node->prev = pool->free;
    pool->free = node;
}
