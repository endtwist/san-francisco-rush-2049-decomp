/*
 * scene_node_reparent — moves a scene node under a new parent.
 *
 * Moves scene node `arg0` under parent `arg1`. Does nothing if its current
 * parent (scene_node_find_parent) is already arg1. Otherwise it unlinks the node:
 * with a parent, the parent's child link is replaced by the node's own sibling
 * link without looking for a previous sibling, so the node is expected to be its
 * parent's first child; without one the node is removed from the root chain
 * (head 0x8015B254, or after its predecessor from scene_node_find_prev). Then the
 * node's sibling link is cleared and it is appended under arg1 with
 * scene_node_link.
 *
 * ROM: 0x800A7AE4 (276 bytes)
 */
#include "pp_rt.h"

void pp_scene_node_reparent(s16 arg0, s16 arg1);

void pp_scene_node_reparent(s16 arg0, s16 arg1)
{
    {
        s16 temp_a0;
        s16 temp_v0;
        s16 temp_v0_2;
        s16 new_var;
        temp_a0 = arg0;
        arg0 = temp_a0;
        temp_v0 = (s16)pp_call_i(0x8009002Cu, "i", "scene_node_find_parent", 1, pp_ai((u32)temp_a0));
        if (temp_v0 == -1 || temp_v0 != arg1)
            {
                if (temp_v0 >= 0)
                    {
                        new_var = pp_ld_s16(0x8012E700u + (u32)(arg0 * 68) * 1u + 24 * 1u);
                        pp_st_s16(0x8012E700u + (u32)(temp_v0 * 68) * 1u + 22 * 1u, new_var);
                    }
                else
                    {
                        arg0 = arg0;
                        if (arg0 == pp_ld_s16(0x8015B254u))
                            {
                                pp_st_s16(0x8015B254u, pp_ld_s16(0x8012E700u + (u32)(arg0 * 68) * 1u + 24 * 1u));
                            }
                        else
                            {
                                temp_v0_2 = (s16)pp_call_i(0x8008FFD0u, "i", "scene_node_find_prev", 1, pp_ai((u32)arg0));
                                if (temp_v0_2 >= 0)
                                    {
                                        pp_st_s16(0x8012E700u + (u32)(temp_v0_2 * 68) * 1u + 24 * 1u, pp_ld_s16(0x8012E700u + (u32)(arg0 * 68) * 1u + 24 * 1u));
                                    }
                            }
                    }
                pp_st_s16(0x8012E700u + (u32)(arg0 * 68) * 1u + 24 * 1u, -1);
                pp_call_v(0x8008E19Cu, "ii", "scene_node_link", 2, pp_ai((u32)arg0), pp_ai((u32)arg1));
            }
    }
}

PPRet pp_thunk_scene_node_reparent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_scene_node_reparent((s16)a[0].v.i, (s16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_scene_node_reparent = { "scene_node_reparent", 0x800A7AE4u, "ii", 'v', 32, pp_thunk_scene_node_reparent, 'g' };
