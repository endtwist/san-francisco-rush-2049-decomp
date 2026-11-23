/*
 * scene_node_hide — sets the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Sets the hidden bits of a scene node. Nodes are 68-byte records in the table at
 * 0x8012E700; flags is the first word, child is s16 +22, sibling is s16 +24
 * (-1 ends a chain). Node `a`, mode and mask `v`:
 *   mode 0  sets bit 31 (hidden everywhere) on this node only;
 *   mode 1  sets the per-view bits `v << 8` on this node only;
 *   mode 2  sets `v << 8` on this node and hides its whole child chain (mode 3);
 *   mode 3  sets `v << 8` on this node, recurses into its children and goes on
 *           to its siblings until the chain ends.
 * Other mode values do nothing.
 *
 * ROM: 0x8008AE8C (372 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"

void scene_node_hide(s32 node, s32 mode, u32 views);

/* Hides a node. mode 0: the whole-node bit (flags bit 31). 1: the per-view bits (views << 8) of this node. 2: those bits on this node
 * and, for its child chain, on every node below (mode 3). 3: the bits on this node and its later siblings, recursing into each child chain. */
void scene_node_hide(s32 node, s32 mode, u32 views)
{
    switch (mode) {
    case 0:
        SCENE_NODE(node).flags |= SCENE_NODE_HIDDEN;
        break;
    case 1:
        SCENE_NODE(node).flags |= views << 8;
        break;
    case 2: {
        s32 child;

        SCENE_NODE(node).flags |= views << 8;
        child = SCENE_NODE(node).child;
        if (child != -1)
            scene_node_hide(child, 3, views);
        break;
    }
    case 3:
        do {
            s32 child;

            SCENE_NODE(node).flags |= views << 8;
            child = SCENE_NODE(node).child;
            if (child != -1)
                scene_node_hide(child, 3, views);
            node = SCENE_NODE(node).sibling;
        } while (node != -1);
        break;
    }
}

PPRet pp_thunk_scene_node_hide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_hide((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_hide = { "scene_node_hide", 0x8008AE8Cu, "iii", 'v', 32, pp_thunk_scene_node_hide, 'g' };
