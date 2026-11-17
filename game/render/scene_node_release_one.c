/*
 * scene_node_release_one — frees a single scene node.
 *
 * Frees the single scene node `arg0` through scene_node_free, with both of its
 * other arguments zero.
 *
 * ROM: 0x80090254 (48 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_release_one(s16 arg0);

void pp_scene_node_release_one(s16 arg0)
{
    {
        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)arg0), pp_ai(0), pp_ai(0));
    }
}

PPRet pp_thunk_scene_node_release_one(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_release_one((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release_one = { "scene_node_release_one", 0x80090254u, "i", 'v', 32, pp_thunk_scene_node_release_one, 'g' };
