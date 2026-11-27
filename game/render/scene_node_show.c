/*
 * scene_node_show — clears the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Clears the hidden bits of a scene node; the counterpart of scene_node_hide. Node `a`, mode and mask `v`; the bits cleared are `(v << 8) | bit 31`:
 *   mode 0  this node only;
 *   mode 1  this node and its child chain (the children are walked with mode 2);
 *   mode 2  this node, its children and then its siblings, until the chain ends.
 * The original has a third `mode == 0` branch that can never run (it would clear bit 31 and set `v << 8`); it is kept as it is. Other modes do
 * nothing. Mode 0 on node -1 (no node) clears the bits where the original does, in the word before models[0] (scene_node_flags_put,
 * scene_native.h).
 *
 * ROM: 0x8008B0D8 (404 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

/* The inverse of scene_node_hide: clears the whole-node bit and the per-view bits (views << 8). mode 0: this node. 1: this node and the
 * child chain below it (mode 2). 2: this node and its later siblings, recursing into each child chain. (The ROM tests mode 0 twice:
 * the second test, which would keep bit 31 and set the view bits, can never be reached.) */
void scene_node_show(s32 node, s32 mode, u32 views)
{
    u32 clear = (views << 8) | SCENE_NODE_HIDDEN;

    /* the node is the s16 of the argument, as in scene_node_hide: the original reads models[(s16)a] and stores through a * 68 */
    node = (s16)node;
    switch (mode) {
    case 0:
        scene_node_flags_put(node, scene_node_flags_get(node) & ~clear);
        break;
    case 1: {
        s32 child;

        SCENE_NODE(node).flags &= ~clear;
        child = SCENE_NODE(node).child;
        if (child != -1)
            scene_node_show(child, 2, views);
        break;
    }
    case 2:
        do {
            s32 child;

            SCENE_NODE(node).flags &= ~clear;
            child = SCENE_NODE(node).child;
            if (child != -1)
                scene_node_show(child, 2, views);
            node = SCENE_NODE(node).sibling;
        } while (node != -1);
        break;
    }
}
