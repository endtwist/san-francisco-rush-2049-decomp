/*
 * pool_node_remove — returns a node to its pool's free list.
 *
 * Nodes are linked backwards through their first word (+0, prev) and, for a
 * doubly-linked pool (flag at pool+0), forwards through +4 (next); the active
 * list pointer (pool+16) refers to the last node. The node is unlinked from the
 * active list (a singly-linked pool is scanned from the active pointer), then
 * pushed on the free list (pool+20). A null node is ignored.
 *
 * ROM: 0x800AFA84 (164 bytes)
 * Native: the pool is a Pool with pointer active and free, a node a PoolNode (prev, next). The nodes of the game's pools are records of many types (the level objects, the effect nodes, ...) whose link words the model keeps as u32 members, so the thunk presents them as typed shadows (nat_links.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_links.h"
#include "native/nat.h"

typedef struct PoolNode PoolNode;
struct PoolNode { PoolNode *prev; PoolNode *next; };
typedef struct Pool { u8 doubly; PoolNode *active; PoolNode *free; } Pool;

void pp_pool_node_remove(Pool *pool, PoolNode *node);

/* Unlinks `node` from the pool's active chain and pushes it on the free chain (node->prev = old free head, free = node). */
void pp_pool_node_remove(Pool *pool, PoolNode *node)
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

PPRet pp_thunk_pool_node_remove(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 pa = a[0].v.i, active = nb_get_u32(pa + 16), free0 = nb_get_u32(pa + 20);
    Pool pool;
    pool.doubly = (u8)(nb_get_u32(pa) >> 24);
    pool.active = (PoolNode *)lk_load(active, 0, 0);
    pool.free = (PoolNode *)lk_load(free0, 0, 0);
    pp_pool_node_remove(&pool, (PoolNode *)lk_load(a[1].v.i, 0, 0));
    lk_store();
    if (lk_n64(pool.active) != active) nb_put_u32(pa + 16, lk_n64(pool.active));
    if (lk_n64(pool.free) != free0) nb_put_u32(pa + 20, lk_n64(pool.free));
    lk_free();
    return r;
}
const PPPortInfo pp_info_pool_node_remove = { "pool_node_remove", 0x800AFA84u, "ii", 'v', 32, pp_thunk_pool_node_remove, 'g' };
