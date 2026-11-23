/*
 * scene_node_show — clears the hidden bits of a scene node, and optionally of its children and siblings.
 *
 * Clears the hidden bits of a scene node; the counterpart of scene_node_hide.
 * Node `a`, mode and mask `v`; the bits cleared are `(v << 8) | bit 31`:
 *   mode 0  this node only;
 *   mode 1  this node and its child chain (the children are walked with mode 2);
 *   mode 2  this node, its children and then its siblings, until the chain ends.
 * The original has a third `mode == 0` branch that can never run (it would clear
 * bit 31 and set `v << 8`); it is kept as it is. Other modes do nothing.
 *
 * ROM: 0x8008B0D8 (404 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"

void scene_node_show(s32 node, s32 mode, u32 views);

/* The inverse of scene_node_hide: clears the whole-node bit and the per-view bits (views << 8). mode 0: this node. 1: this node and the
 * child chain below it (mode 2). 2: this node and its later siblings, recursing into each child chain. (The ROM tests mode 0 twice:
 * the second test, which would keep bit 31 and set the view bits, can never be reached.) */
void scene_node_show(s32 node, s32 mode, u32 views)
{
    u32 clear = (views << 8) | SCENE_NODE_HIDDEN;

    switch (mode) {
    case 0:
        SCENE_NODE(node).flags &= ~clear;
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

PPRet pp_thunk_scene_node_show(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_show((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_show = { "scene_node_show", 0x8008B0D8u, "iii", 'v', 32, pp_thunk_scene_node_show, 'g' };
