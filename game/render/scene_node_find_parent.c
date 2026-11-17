/*
 * scene_node_find_parent — finds the scene node whose first child is a given node.
 *
 * Scans the live scene nodes (68-byte records at 0x8012E700, count at
 * 0x80156990) for one whose child field (+22) equals the argument. Returns
 * its index, or -1 when there is none (the node is not a first child).
 *
 * ROM: 0x8009002C (92 bytes)
 */
#include "pp_rt.h"

s16 pp_scene_node_find_parent(s16 arg0);

s16 pp_scene_node_find_parent(s16 arg0)
{
    {
        s16 new_var;
        s32 var_v1;
        u32 var_a1;
        var_v1 = 0;
        new_var = arg0;
        if (pp_ld_s32(0x80156990u) > 0)
            {
                var_a1 = 0x8012E700u;
loop_2:
                if (new_var == pp_ld_s16(var_a1 + 22 * 1u))
                    {
                        new_var = (s16)var_v1;
                        return new_var;
                    }
                var_v1 = var_v1 + 1;
                var_a1 = var_a1 + 17 * 4u;
                if (var_v1 < pp_ld_s32(0x80156990u))
                    goto loop_2;
            }
        return -1;
    }
}

PPRet pp_thunk_scene_node_find_parent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_scene_node_find_parent((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_find_parent = { "scene_node_find_parent", 0x8009002Cu, "i", 'i', 16, pp_thunk_scene_node_find_parent, 'g' };
