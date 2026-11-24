/*
 * effect_node_alloc — takes an effect node from the free list.
 *
 * Returns NULL when the free list is empty. Otherwise it pops the node, raises
 * the live count and the high-water mark, clears the node's link and fields
 * count, state, link, value and callback, and sets its scene-node handle to -1.
 * The node is not linked into the active list; the caller does that.
 *
 * ROM: 0x80090284 (132 bytes)
 */
#include "native/types.h"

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
