/*
 * poly_pool_reset — empties and re-initialises the poly record pool.
 *
 * Walks the pool at 0x80155220: for each active node it frees the node's data
 * record (poly_record_free) and returns the node to the free list
 * (pool_node_remove). It then re-initialises the pool for 100 nodes of 36 bytes
 * at 0x80155B30 in doubly-linked mode, rebuilds the free list
 * (pool_linked_list_init) and zeroes the 2208 bytes at 0x80155290.
 *
 * ROM: 0x800B0580 (152 bytes)
 * Native: the pool header is skid_pool (typed active / free) with its count, size, node memory and flag words, the nodes are effect_objs[100],
 * the zeroed bytes skid_marks[24] (92 bytes each on the N64). The pool functions are called directly on the header and the nodes as PoolHdr and PoolNode
 * (native/nat_pool.h; the layout of the model's records is checked below).
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include <stddef.h>
#include "native/nat.h"
#include "native/nat_pool.h"

void poly_record_free(s32 record);   /* game/render/poly_record_free.c */
void pp_poly_pool_reset(void);

_Static_assert(offsetof(SkidPool, doubly) == offsetof(PoolHdr, doubly) && offsetof(SkidPool, count) == offsetof(PoolHdr, count) &&
               offsetof(SkidPool, size) == offsetof(PoolHdr, size) && offsetof(SkidPool, mem) == offsetof(PoolHdr, mem) &&
               offsetof(SkidPool, active) == offsetof(PoolHdr, active) && offsetof(SkidPool, free) == offsetof(PoolHdr, free) &&
               sizeof(SkidPool) == sizeof(PoolHdr), "SkidPool is a PoolHdr");
_Static_assert(offsetof(EffectObj, next) == offsetof(PoolNode, prev) && offsetof(EffectObj, pool_next) == offsetof(PoolNode, next), "EffectObj starts with the two pool links");

/* poly_pool_reset @ 0x800B0580 */
void pp_poly_pool_reset(void)
{
    EffectObj *node;
    while (skid_pool.active != NULL) {
        node = skid_pool.active;
        poly_record_free((s32)node->handle);
        pp_pool_node_remove((PoolHdr *)&skid_pool, (PoolNode *)node);
    }
    skid_pool.mem = effect_objs;
    skid_pool.count = 100;
    skid_pool.size = 36;
    skid_pool.doubly = 1;
    pp_pool_linked_list_init((PoolHdr *)&skid_pool, sizeof effect_objs[0]);
    memset(skid_marks, 0, sizeof skid_marks);
}

PPRet pp_thunk_poly_pool_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_poly_pool_reset();
    return r;
}
const PPPortInfo pp_info_poly_pool_reset = { "poly_pool_reset", 0x800B0580u, "", 'v', 32, pp_thunk_poly_pool_reset, 'g' };
