/*
 * effect_node_free — returns an effect node to the free list.
 *
 * Hides the node's scene node (handle, if non-negative), clears its unk_14 and
 * handle, and when unlink is non-zero removes it from the active list. The node
 * is then pushed on the free list, the live count drops by one and the
 * high-water mark is kept at least as large as the count.
 *
 * ROM: 0x8009079C (260 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef effect_node_free   /* rom_calls.h names the registry call; this file defines the function */

void effect_node_free(EffectNode *node, s32 unlink);

void effect_node_free(EffectNode *node, s32 unlink)
{
    if (node->handle >= 0)
        scene_node_hide((s32)node->handle, 1, 15);
    node->unk_14 = 0;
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

PPRet pp_thunk_effect_node_free(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    effect_node_free((EffectNode *)nat_ptr(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_effect_node_free = { "effect_node_free", 0x8009079Cu, "ii", 'v', 32, pp_thunk_effect_node_free, 'g' };
