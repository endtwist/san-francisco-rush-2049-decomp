/*
 * scene_node_last_sibling — finds the last node of a sibling chain.
 *
 * Returns the last node of a sibling chain, starting at node `arg0`.
 * Follows the sibling link (s16 +24) until it is negative or comes back round
 * to the starting node, so a circular chain also terminates.
 *
 * ROM: 0x8008E144 (88 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"

s16 scene_node_last_sibling(s16 node);

s16 scene_node_last_sibling(s16 node)
{
    s16 last;
    s16 next = node;

    do {
        last = next;
        next = SCENE_NODE(last).sibling;
    } while (next >= 0 && next != node);
    return last;
}

PPRet pp_thunk_scene_node_last_sibling(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)scene_node_last_sibling((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_last_sibling = { "scene_node_last_sibling", 0x8008E144u, "i", 'i', 16, pp_thunk_scene_node_last_sibling, 'g' };
