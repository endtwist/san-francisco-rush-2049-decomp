/*
 * scene_node_visible — tells whether a scene node is visible in a view.
 *
 * Tells whether scene node `arg0` counts as visible in view `arg1`: 1 if the
 * node's flag bit (256 << view) is clear. If it is set and the node has a child
 * (s16 +22), the result is whatever 0x8009DC50 says about that child for the
 * same view; otherwise 0.
 *
 * ROM: 0x8009DD18 (112 bytes)
 */
#include "native/types.h"
#include "scene_native.h"
s32 scene_chain_visible(const ModelRec *node, s32 view);

s32 scene_node_visible(const ModelRec *node, s32 view);

/* 1 if the node is not hidden in `view`, else whether a node of its child chain is not. */
s32 scene_node_visible(const ModelRec *node, s32 view)
{
    if (!(node->flags & ((u32)256 << (view & 31))))
        return 1;
    if (node->child >= 0 && scene_chain_visible(&SCENE_NODE(node->child), view) != 0)
        return 1;
    return 0;
}
