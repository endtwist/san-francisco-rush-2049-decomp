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

s32 pp_scene_node_visible(u32 arg0, s32 arg1);

s32 pp_scene_node_visible(u32 arg0, s32 arg1)
{
    {
        u32 new_var3;
        u32 new_var2;
        s16 temp_v0;
        u32 new_var;
        new_var2 = arg0;
        new_var2 = new_var2 + 0 * 1u;
        new_var3 = arg0;
        if (!(pp_ld_s32(new_var2) & (256 << (arg1 & 31))))
            {
                return 1;
            }
        new_var = new_var3;
        temp_v0 = pp_ld_s16(new_var + 22 * 1u);
        if (temp_v0 >= 0 && (s32)pp_call_i(0x8009DC50u, "ii", "track_collision", 2, pp_ai((u32)(temp_v0 * 68) * 1u + (new_var3 = 0x8012E700u)), pp_ai((u32)arg1)) != 0)
            {
                return 1;
            }
        return 0;
    }
}

PPRet pp_thunk_scene_node_visible(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_scene_node_visible(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_visible = { "scene_node_visible", 0x8009DD18u, "ii", 'i', 32, pp_thunk_scene_node_visible, 'g' };
