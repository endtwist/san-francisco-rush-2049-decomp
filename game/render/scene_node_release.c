/*
 * scene_node_release — frees a scene node, optionally with its children.
 *
 * Frees scene node `arg0` through scene_node_free, passing `arg1` as the flag
 * that also frees its children, and no third argument.
 *
 * ROM: 0x80090228 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#undef scene_node_release   /* rom_calls.h: the registry call of this function */

void scene_node_release(s16 node, s32 free_children);

/* frees scene node `node`; with free_children also the nodes below it (no sibling chain) */
void scene_node_release(s16 node, s32 free_children)
{
    scene_node_free(node, free_children, 0);
}

PPRet pp_thunk_scene_node_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    scene_node_release((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release = { "scene_node_release", 0x80090228u, "ii", 'v', 32, pp_thunk_scene_node_release, 'g' };
