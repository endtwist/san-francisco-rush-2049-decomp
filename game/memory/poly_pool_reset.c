/*
 * poly_pool_reset — empties and re-initialises the poly record pool.
 *
 * Walks skid_pool: for each active node it frees the node's data record (poly_record_free) and
 * returns the node to the free list (pool_node_remove). It then re-initialises the pool for 100
 * nodes of 36 bytes in effect_objs in doubly-linked mode, rebuilds the free list
 * (pool_linked_list_init) and zeroes skid_marks.
 *
 * The pool header is skid_pool (typed active / free) with its count, size, node memory and flag
 * words, the nodes are effect_objs[100]. The pool functions are called directly on the header and
 * the nodes as PoolHdr and PoolNode (native/nat_pool.h; the layout of the model's records is
 * checked below).
 *
 * ROM: 0x800B0580 (152 bytes)
 */
#include <string.h>
#include "native/types.h"
#include <stddef.h>
#include "native/nat_pool.h"
#include "render/poly_native.h"

void poly_record_free(s32 record);   /* game/render/poly_record_free.c */
void pp_poly_pool_reset(void);

_Static_assert(offsetof(SkidPool, doubly) == offsetof(PoolHdr, doubly) && offsetof(SkidPool, count) == offsetof(PoolHdr, count) &&
               offsetof(SkidPool, size) == offsetof(PoolHdr, size) && offsetof(SkidPool, mem) == offsetof(PoolHdr, mem) &&
               offsetof(SkidPool, active) == offsetof(PoolHdr, active) && offsetof(SkidPool, free) == offsetof(PoolHdr, free) &&
               sizeof(SkidPool) == sizeof(PoolHdr), "SkidPool is a PoolHdr");
_Static_assert(offsetof(EffectObj, next) == offsetof(PoolNode, prev) && offsetof(EffectObj, pool_next) == offsetof(PoolNode, next), "EffectObj starts with the two pool links");

void pp_poly_pool_reset(void)
{
    EffectObj *node;
    while (skid_pool.active != NULL) {
        node = skid_pool.active;
        poly_record_free(poly_record_of((u32)node->handle));   /* the node holds the record's address */
        pp_pool_node_remove((PoolHdr *)&skid_pool, (PoolNode *)node);
    }
    skid_pool.mem = effect_objs;
    skid_pool.count = 100;
    skid_pool.size = 36;
    skid_pool.doubly = 1;
    pp_pool_linked_list_init((PoolHdr *)&skid_pool, sizeof effect_objs[0]);
    memset(skid_marks, 0, sizeof skid_marks);
}
