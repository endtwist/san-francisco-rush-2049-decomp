/*
 * scene_node_reparent — moves a scene node under a new parent.
 *
 * Moves scene node `arg0` under parent `arg1`. Does nothing if its current
 * parent (scene_node_find_parent) is already arg1. Otherwise it unlinks the node:
 * with a parent, the parent's child link is replaced by the node's own sibling
 * link without looking for a previous sibling, so the node is expected to be its
 * parent's first child; without one the node is removed from the root chain
 * (head 0x8015B254, or after its predecessor from scene_node_find_prev). Then the
 * node's sibling link is cleared and it is appended under arg1 with
 * scene_node_link.
 *
 * ROM: 0x800A7AE4 (276 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef scene_node_reparent      /* rom_calls.h: the registry call of this function */

void scene_node_reparent(s16 node, s16 parent);

/* scene_node_reparent @ 0x800A7AE4 */
void scene_node_reparent(s16 node, s16 parent)
{
    s16 old_parent = (s16)scene_node_find_parent(node);
    s16 prev;

    if (old_parent != -1 && old_parent == parent)
        return;
    if (old_parent >= 0) {
        /* the node is taken to be its parent's first child: the parent's child link becomes the node's sibling */
        NAT_AT(models, old_parent).child = NAT_AT(models, node).sibling;
    } else if (node == scene.root) {
        scene.root = NAT_AT(models, node).sibling;
    } else {
        prev = (s16)scene_node_find_prev(node);
        if (prev >= 0)
            NAT_AT(models, prev).sibling = NAT_AT(models, node).sibling;
    }
    NAT_AT(models, node).sibling = -1;
    scene_node_link(node, parent);
}

PPRet pp_thunk_scene_node_reparent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_reparent((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_reparent = { "scene_node_reparent", 0x800A7AE4u, "ii", 'v', 32, pp_thunk_scene_node_reparent, 'g' };
