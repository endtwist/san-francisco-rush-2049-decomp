/*
 * scene_chain_visible — tells whether any node of a scene sibling chain is visible for a view.
 *
 * Takes a scene node (68-byte records at 0x8012E700) and a view number.
 * A node is hidden for the view when bit (8 + view) of its flags is set.
 * Walks the node and its later siblings (+24); returns 1 as soon as a node is
 * not hidden, or when the chain below a node's first child (+22) holds a
 * visible one (recursive), and 0 when the whole chain is hidden.
 *
 * ROM: 0x8009DC50 (200 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

s32 scene_chain_visible(const ModelRec *node, s32 view);

/* 1 if any node of the chain starting at `node` (its child chains recursively, its later siblings in a loop) is not hidden in `view`. */
s32 scene_chain_visible(const ModelRec *node, s32 view)
{
    u32 hidden = (u32)256 << (view & 31);

    for (;;) {
        if (!(node->flags & hidden))
            return 1;
        if (node->child >= 0 && scene_chain_visible(&SCENE_NODE(node->child), view))
            return 1;
        if (node->sibling < 0)
            return 0;
        node = &SCENE_NODE(node->sibling);
    }
}
