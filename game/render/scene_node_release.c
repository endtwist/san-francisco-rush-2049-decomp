/*
 * scene_node_release — frees a scene node, optionally with its children.
 *
 * Frees scene node `arg0` through scene_node_free, passing `arg1` as the flag
 * that also frees its children, and no third argument.
 *
 * ROM: 0x80090228 (44 bytes)
 */
#include "native/types.h"
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

void scene_node_release(s16 node, s32 free_children);

/* frees scene node `node`; with free_children also the nodes below it (no sibling chain) */
void scene_node_release(s16 node, s32 free_children)
{
    scene_node_free(node, free_children, 0);
}
