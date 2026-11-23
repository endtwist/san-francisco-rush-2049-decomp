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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_links.h"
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

PPRet pp_thunk_obj_pool_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 pa = a[0].v.i, active = nb_get_u32(pa + 16), free0 = nb_get_u32(pa + 20);
    PoolHdr pool;
    PoolNode *node;
    memset(&pool, 0, sizeof pool);
    pool.doubly = (u8)(nb_get_u32(pa) >> 24);
    pool.active = (PoolNode *)lk_load(active, 0, 0);
    pool.free = (PoolNode *)lk_load(free0, 0, 0);
    node = pp_obj_pool_alloc(&pool);
    lk_store();
    if (lk_n64(pool.active) != active) nb_put_u32(pa + 16, lk_n64(pool.active));
    if (lk_n64(pool.free) != free0) nb_put_u32(pa + 20, lk_n64(pool.free));
    r.i = lk_n64(node);
    lk_free();
    return r;
}
const PPPortInfo pp_info_obj_pool_alloc = { "obj_pool_alloc", 0x8008E3C0u, "i", 'i', 32, pp_thunk_obj_pool_alloc, 'g' };
