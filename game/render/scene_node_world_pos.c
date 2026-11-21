/*
 * scene_node_world_pos — sums a scene node's position with its ancestors'.
 *
 * Writes into the vec3 `arg0` the position of scene node `arg1`: the sum of
 * the positions (transform record +36..+44) of the node and of each ancestor,
 * found one at a time with scene_parent_find until it returns -1.
 *
 * ROM: 0x800ABBD0 (248 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "scene_native.h"
#include "thunk_words.h"
#include "rom_calls.h"
#undef scene_node_world_pos   /* rom_calls.h names the registry call; this file defines the function */

void scene_node_world_pos(f32 *out, s32 node);

/* Component k (x, y, z) of the translation of a node's object record (at +36 of the record the node's object handle word addresses).
 * The record is resource or heap data of the renderer: each component is read where the state keeps it. */
static f32 node_position(s32 node, u32 k)
{
    return *(const f32 *)nat_map_host(nat_map_n64(SCENE_NODE(node).obj) + 36 + 4 * k);
}

/* The world position of a node: its own translation plus that of every ancestor. */
void scene_node_world_pos(f32 *out, s32 node)
{
    s32 ancestor;

    out[0] = node_position(node, 0);
    out[1] = node_position(node, 1);
    out[2] = node_position(node, 2);
    ancestor = (s16)scene_parent_find((s16)node);
    while (ancestor != -1) {
        out[0] = out[0] + node_position(ancestor, 0);
        out[1] = out[1] + node_position(ancestor, 1);
        out[2] = out[2] + node_position(ancestor, 2);
        ancestor = (s16)scene_parent_find((s16)ancestor);
    }
}

PPRet pp_thunk_scene_node_world_pos(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    ThunkWords out;

    scene_node_world_pos((f32 *)thunk_words_load(&out, a[0].v.i, 3), (s32)a[1].v.i);
    thunk_words_store(&out);
    return r;
}
const PPPortInfo pp_info_scene_node_world_pos = { "scene_node_world_pos", 0x800ABBD0u, "ii", 'v', 32, pp_thunk_scene_node_world_pos, 'g' };
