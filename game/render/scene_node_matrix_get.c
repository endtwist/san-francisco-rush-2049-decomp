/*
 * scene_node_matrix_get — returns a scene node's transform record pointer.
 *
 * Returns the word at +8 of scene node `arg0` (the pointer to the node's
 * transform record: a 3x3 matrix followed by the position at +36).
 *
 * ROM: 0x8008B3A0 (40 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"

u32 scene_node_matrix_get(s16 index);

/* The word is the node's object handle (an N64 address word of the model data): handed back unchanged. */
u32 scene_node_matrix_get(s16 index)
{
    const Xform *obj = NAT_AT(models, index).obj;

    return obj ? nat_map_n64(obj) : 0;
}

PPRet pp_thunk_scene_node_matrix_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = scene_node_matrix_get((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_matrix_get = { "scene_node_matrix_get", 0x8008B3A0u, "i", 'i', 32, pp_thunk_scene_node_matrix_get, 'g' };
