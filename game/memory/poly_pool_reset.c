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
 * the zeroed bytes skid_marks[24] (92 bytes each on the N64). The pool functions stay registry calls.
 */
#include "pp_rt.h"
#include <string.h>
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

#undef poly_record_free   /* the native function (game/render/poly_record_free.c) is called directly */
void poly_record_free(s32 record);
void pp_poly_pool_reset(void);

/* poly_pool_reset @ 0x800B0580 */
void pp_poly_pool_reset(void)
{
    EffectObj *node;
    while (skid_pool.active != NULL) {
        node = skid_pool.active;
        poly_record_free((s32)node->handle);
        pool_node_remove(nat_map_n64(&skid_pool), nat_map_n64(node));
    }
    skid_pool.mem = effect_objs;
    skid_pool.count = 100;
    skid_pool.size = 36;
    skid_pool.doubly = 1;
    pool_linked_list_init(nat_map_n64(&skid_pool));
    memset(skid_marks, 0, sizeof skid_marks);
}

PPRet pp_thunk_poly_pool_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_poly_pool_reset();
    return r;
}
const PPPortInfo pp_info_poly_pool_reset = { "poly_pool_reset", 0x800B0580u, "", 'v', 32, pp_thunk_poly_pool_reset, 'g' };
