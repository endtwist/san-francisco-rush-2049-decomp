/*
 * scene_node_release — frees a scene node, optionally with its children.
 *
 * Frees scene node `arg0` through scene_node_free, passing `arg1` as the flag
 * that also frees its children, and no third argument.
 *
 * ROM: 0x80090228 (44 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_release(s16 arg0, s32 arg1);

void pp_scene_node_release(s16 arg0, s32 arg1)
{
    {
        pp_call_v(0x80090088u, "iii", "scene_node_free", 3, pp_ai((u32)arg0), pp_ai((u32)arg1), pp_ai(0));
    }
}

PPRet pp_thunk_scene_node_release(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_release((s16)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_release = { "scene_node_release", 0x80090228u, "ii", 'v', 32, pp_thunk_scene_node_release, 'g' };
