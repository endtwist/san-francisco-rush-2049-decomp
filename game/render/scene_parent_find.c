/*
 * scene_parent_find — finds the parent of a scene node.
 *
 * Returns the index of the scene node that has `child` in its child chain, or
 * -1. Searches the nodes 0 to count-1 (count at 0x80156990) in order, checking
 * each node's first child and then that child's siblings.
 *
 * ROM: 0x800A7BF8 (164 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"

s16 scene_parent_find(s16 child);

/* The node that has `child` anywhere in its child chain (its first child or a later sibling of it), else -1. */
s16 scene_parent_find(s16 child)
{
    s32 i;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        s16 link = SCENE_NODE(i).child;

        if (child == link)
            return (s16)i;
        while (link != -1) {
            link = SCENE_NODE(link).sibling;
            if (child == link)
                return (s16)i;
        }
    }
    return -1;
}

PPRet pp_thunk_scene_parent_find(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)scene_parent_find((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_parent_find = { "scene_parent_find", 0x800A7BF8u, "i", 'i', 16, pp_thunk_scene_parent_find, 'g' };
