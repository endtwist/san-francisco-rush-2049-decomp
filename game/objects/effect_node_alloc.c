/*
 * effect_node_alloc — takes an effect node from the free list.
 *
 * Returns NULL when the free list is empty. Otherwise it pops the node, raises
 * the live count and the high-water mark, clears the node's link and fields
 * count, state, link, value and unk_14, and sets its scene-node handle to -1.
 * The node is not linked into the active list; the caller does that.
 *
 * ROM: 0x80090284 (132 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

EffectNode *effect_node_alloc(void);

EffectNode *effect_node_alloc(void)
{
    EffectNode *node = (EffectNode *)effect_free_list;
    if (node == NULL)
        return NULL;
    effect_free_list = node->next;
    effect_node_count = (s16)(effect_node_count + 1);
    if (effect_node_count > effect_node_peak)
        effect_node_peak = effect_node_count;
    node->next = NULL;
    node->count = 0;
    node->handle = -1;
    node->state = 0;
    node->link = NULL;
    node->callback = 0;
    node->value = 0.0f;
    return node;
}

PPRet pp_thunk_effect_node_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        EffectNode *n = effect_node_alloc();
        r.i = n ? nat_map_n64(n) : 0;
    }
    return r;
}
const PPPortInfo pp_info_effect_node_alloc = { "effect_node_alloc", 0x80090284u, "", 'i', 32, pp_thunk_effect_node_alloc, 'g' };
