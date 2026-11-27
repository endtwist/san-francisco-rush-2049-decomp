/*
 * scene_node_hide — sets the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Nodes are entries of models; flags is the first word, child and sibling are the s16 links (-1 ends a chain). Node `a`, mode and mask `v`:
 *   mode 0  sets bit 31 (hidden everywhere) on this node only;
 *   mode 1  sets the per-view bits `v << 8` on this node only;
 *   mode 2  sets `v << 8` on this node and hides its whole child chain (mode 3);
 *   mode 3  sets `v << 8` on this node, recurses into its children and goes on to its siblings until the chain ends.
 * Other mode values do nothing. Modes 0 and 1 on node -1 (no node) set the bits where the original does, in the word before models[0]
 * (scene_node_flags_put, scene_native.h).
 *
 * ROM: 0x8008AE8C (372 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

/* Hides a node. mode 0: the whole-node bit (flags bit 31). 1: the per-view bits (views << 8) of this node. 2: those bits on this node
 * and, for its child chain, on every node below (mode 3). 3: the bits on this node and its later siblings, recursing into each child chain. */
void scene_node_hide(s32 node, s32 mode, u32 views)
{
    /* the node is the s16 of the argument: the original reads models[(s16)a] and stores through a * 68 (an s16 index sign-extended, or one whose
     * bits 30 / 31 are set, names the same node: 0x40000000 * 68 is 0 mod 2^32) */
    node = (s16)node;
    switch (mode) {
    case 0:
        scene_node_flags_put(node, scene_node_flags_get(node) | SCENE_NODE_HIDDEN);
        break;
    case 1:
        scene_node_flags_put(node, scene_node_flags_get(node) | views << 8);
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
