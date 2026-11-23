/*
 * scene_node_find_parent — finds the scene node whose first child is a given node.
 *
 * Scans the live scene nodes (68-byte records at 0x8012E700, count at
 * 0x80156990) for one whose child field (+22) equals the argument. Returns
 * its index, or -1 when there is none (the node is not a first child).
 *
 * ROM: 0x8009002C (92 bytes)
 */
#include "native/types.h"
#include "scene_native.h"

s16 scene_node_find_parent(s16 node);

s16 scene_node_find_parent(s16 node)
{
    s32 i;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        if (node == SCENE_NODE(i).child)
            return (s16)i;
    }
    return -1;
}
