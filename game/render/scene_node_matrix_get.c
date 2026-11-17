/*
 * scene_node_matrix_get — returns a scene node's transform record pointer.
 *
 * Returns the word at +8 of scene node `arg0` (the pointer to the node's
 * transform record: a 3x3 matrix followed by the position at +36).
 *
 * ROM: 0x8008B3A0 (40 bytes)
 */
#include "pp_rt.h"

s32 pp_scene_node_matrix_get(s16 arg0);

s32 pp_scene_node_matrix_get(s16 arg0)
{
    {
        return pp_ld_s32(0x8012E708u + (u32)(arg0 * 68) * 1u);
    }
}

PPRet pp_thunk_scene_node_matrix_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_node_matrix_get((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_matrix_get = { "scene_node_matrix_get", 0x8008B3A0u, "i", 'i', 32, pp_thunk_scene_node_matrix_get, 'g' };
