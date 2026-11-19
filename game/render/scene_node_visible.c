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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "rom_calls.h"
#undef scene_node_visible   /* rom_calls.h names the registry call; this file defines the function */

s32 scene_node_visible(const ModelRec *node, s32 view);

/* 1 if the node is not hidden in `view`, else whether a node of its child chain is not. */
s32 scene_node_visible(const ModelRec *node, s32 view)
{
    if (!(node->flags & ((u32)256 << (view & 31))))
        return 1;
    if (node->child >= 0 && scene_chain_visible(nat_map_n64(&SCENE_NODE(node->child)), view) != 0)
        return 1;
    return 0;
}

PPRet pp_thunk_scene_node_visible(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)scene_node_visible((const ModelRec *)nat_ptr(a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_visible = { "scene_node_visible", 0x8009DD18u, "ii", 'i', 32, pp_thunk_scene_node_visible, 'g' };
