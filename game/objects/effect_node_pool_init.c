/*
 * effect_node_pool_init — builds the effect node free list.
 *
 * Links the 100 nodes of the pool into a free list (each handle set to -1),
 * empties the active list and zeroes the live count.
 *
 * ROM: 0x800B2BDC (216 bytes)
 */
#include <assert.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void effect_node_pool_init(void);

void effect_node_pool_init(void)
{
    s32 i;
    const s32 n = (s32)(sizeof effect_node_pool / sizeof effect_node_pool[0]);
    effect_free_list = &effect_node_pool[0];
    for (i = 0; i < n - 1; i++) {
        assert(i + 1 < n);
        effect_node_pool[i].next = &effect_node_pool[i + 1];
        effect_node_pool[i].handle = -1;
    }
    assert(i == n - 1);
    effect_node_pool[i].next = NULL;
    effect_node_pool[i].handle = -1;
    freelist = NULL;
    effect_node_count = 0;
}

PPRet pp_thunk_effect_node_pool_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    effect_node_pool_init();
    return r;
}
const PPPortInfo pp_info_effect_node_pool_init = { "effect_node_pool_init", 0x800B2BDCu, "", 'v', 32, pp_thunk_effect_node_pool_init, 'g' };
