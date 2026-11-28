/*
 * scene_node_show — clears the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Clears the hidden bits of a scene node; the counterpart of scene_node_hide. Node `a`, mode and mask `v`; the bits cleared are `(v << 8) | bit 31`:
 *   mode 0  this node only;
 *   mode 1  this node and its child chain (the children are walked with mode 2);
 *   mode 2  this node, its children and then its siblings, until the chain ends.
 * The original has a third `mode == 0` branch that can never run (it would clear bit 31 and set `v << 8`); it is kept as it is. Other modes do
 * nothing. Node -1 (no node) clears the bits where the original does, in the flags word its address names 68 bytes before models[0]
 * (steady_cam_pos[3].z).
 *
 * ROM: 0x8008B0D8 (404 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

/* The flags word of node a becomes its value & ~bits: read at node (s16)a, stored through a * 68 with the whole argument, as scene_node_hide does
 * (ARRAY_AT: node -1 names the flags word 68 bytes before models[0]) */
static void node_flags_clear(s32 a, u32 bits)
{
    u32 flags = ARRAY_AT(models, (s16)a).flags;

    ARRAY_AT(models, a).flags = flags & ~bits;
}

/* The inverse of scene_node_hide: clears the whole-node bit and the per-view bits (views << 8). mode 0: this node. 1: this node and the
 * child chain below it (mode 2). 2: this node and its later siblings, recursing into each child chain. (The ROM tests mode 0 twice:
 * the second test, which would keep bit 31 and set the view bits, can never be reached.) The links are read at node a, as the store. */
void scene_node_show(s32 node, s32 mode, u32 views)
{
    u32 clear = (views << 8) | SCENE_NODE_HIDDEN;

    switch (mode) {
    case 0:
        node_flags_clear(node, clear);
        break;
    case 1: {
        s32 child;

        node_flags_clear(node, clear);
        child = ARRAY_AT(models, node).child;
        if (child != -1)
            scene_node_show(child, 2, views);
        break;
    }
    case 2:
        do {
            s32 child;

            node_flags_clear(node, clear);
            child = ARRAY_AT(models, node).child;
            if (child != -1)
                scene_node_show(child, 2, views);
            node = ARRAY_AT(models, node).sibling;
        } while (node != -1);
        break;
    }
}
