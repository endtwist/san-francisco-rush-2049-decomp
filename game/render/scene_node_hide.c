/*
 * scene_node_hide — sets the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Nodes are entries of models; flags is the first word, child and sibling are the s16 links (-1 ends a chain). Node `a`, mode and mask `v`:
 *   mode 0  sets bit 31 (hidden everywhere) on this node only;
 *   mode 1  sets the per-view bits `v << 8` on this node only;
 *   mode 2  sets `v << 8` on this node and hides its whole child chain (mode 3);
 *   mode 3  sets `v << 8` on this node, recurses into its children and goes on to its siblings until the chain ends.
 * Other mode values do nothing. Node -1 (no node) sets the bits where the original does, in the flags word its address names 68 bytes before
 * models[0] (steady_cam_pos[3].z).
 *
 * ROM: 0x8008AE8C (372 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

/* The flags word of node a becomes its value | bits. The original reads it at node (s16)a and stores it through a * 68 with the whole argument (an
 * argument whose upper half is not the sign of its low half stores into another place than it read); node -1, the "no node" handle, names the
 * flags word 68 bytes before models[0] like any index the original's address arithmetic forms (ARRAY_AT). */
static void node_flags_or(s32 a, u32 bits)
{
    u32 flags = ARRAY_AT(models, (s16)a).flags;

    ARRAY_AT(models, a).flags = flags | bits;
}

/* Hides a node. mode 0: the whole-node bit (flags bit 31). 1: the per-view bits (views << 8) of this node. 2: those bits on this node
 * and, for its child chain, on every node below (mode 3). 3: the bits on this node and its later siblings, recursing into each child chain.
 * The child and sibling links are read at node a (the whole argument, as the store). */
void scene_node_hide(s32 node, s32 mode, u32 views)
{
    switch (mode) {
    case 0:
        node_flags_or(node, SCENE_NODE_HIDDEN);
        break;
    case 1:
        node_flags_or(node, views << 8);
        break;
    case 2: {
        s32 child;

        node_flags_or(node, views << 8);
        child = ARRAY_AT(models, node).child;
        if (child != -1)
            scene_node_hide(child, 3, views);
        break;
    }
    case 3:
        do {
            s32 child;

            node_flags_or(node, views << 8);
            child = ARRAY_AT(models, node).child;
            if (child != -1)
                scene_node_hide(child, 3, views);
            node = ARRAY_AT(models, node).sibling;
        } while (node != -1);
        break;
    }
}
