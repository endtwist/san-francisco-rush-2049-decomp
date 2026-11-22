/*
 * scene_node_release_one — frees a single scene node.
 *
 * Frees the single scene node `arg0` through scene_node_free, with both of its
 * other arguments zero.
 *
 * ROM: 0x80090254 (48 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void scene_node_free(s16 index, s32 free_children, s32 free_siblings);

void scene_node_release_one(s16 index);

void scene_node_release_one(s16 index)
{
    scene_node_free(index, 0, 0);
}

PPRet pp_thunk_scene_node_release_one(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_release_one((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release_one = { "scene_node_release_one", 0x80090254u, "i", 'v', 32, pp_thunk_scene_node_release_one, 'g' };
