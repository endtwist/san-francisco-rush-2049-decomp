/*
 * scene_node_find_prev — finds the scene node whose next sibling is a given node.
 *
 * Scans the live scene nodes (68-byte records at 0x8012E700, count at
 * 0x80156990) for one whose sibling field (+24) equals the argument. Returns
 * its index, or -1 when there is none.
 *
 * ROM: 0x8008FFD0 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"

s16 scene_node_find_prev(s16 node);

s16 scene_node_find_prev(s16 node)
{
    s32 i;

    for (i = 0; i < SCENE_NODE_COUNT; i++) {
        if (node == SCENE_NODE(i).sibling)
            return (s16)i;
    }
    return -1;
}

PPRet pp_thunk_scene_node_find_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)scene_node_find_prev((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_find_prev = { "scene_node_find_prev", 0x8008FFD0u, "i", 'i', 16, pp_thunk_scene_node_find_prev, 'g' };
