/*
 * effect_node_free — returns an effect node to the free list.
 *
 * Hides the node's scene node (handle, if non-negative), clears its callback and
 * handle, and when unlink is non-zero removes it from the active list. The node
 * is then pushed on the free list, the live count drops by one and the
 * high-water mark is kept at least as large as the count.
 *
 * ROM: 0x8009079C (260 bytes)
 */
#include "native/types.h"
void scene_node_hide(s32 node, s32 mode, u32 views);

void effect_node_free(EffectNode *node, s32 unlink);

void effect_node_free(EffectNode *node, s32 unlink)
{
    if (node->handle >= 0)
        scene_node_hide((s32)node->handle, 1, 15);
    node->callback = 0;
    node->handle = -1;
    if (unlink) {
        EffectNode *head = (EffectNode *)freelist;
        if (node == head) {
            freelist = head->next;
        } else {
            EffectNode *prev = head;
            while (prev != NULL && prev->next != node)
                prev = prev->next;
            if (prev != NULL)
                prev->next = node->next;
        }
    }
    node->next = (EffectNode *)effect_free_list;
    effect_node_count = (s16)(effect_node_count - 1);
    effect_free_list = node;
    if (effect_node_peak < effect_node_count)
        effect_node_peak = effect_node_count;
}
