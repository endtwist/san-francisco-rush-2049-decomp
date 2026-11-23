/*
 * scene_node_release_one — frees a single scene node.
 *
 * Frees the single scene node `arg0` through scene_node_free, with both of its
 * other arguments zero.
 *
 * ROM: 0x80090254 (48 bytes)
 */
#include "native/types.h"
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

void scene_node_release_one(s16 index);

void scene_node_release_one(s16 index)
{
    scene_node_free(index, 0, 0);
}
