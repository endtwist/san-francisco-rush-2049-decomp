/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : physics_velocity_clamp
 *   ROM addr : 0x800B9A0C   size: 344 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/physics_velocity_clamp.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_road_node_walk_check(s32 node, s32 depth);
s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth);

static /* road_node_walk_check @ 0x800B98D8: mechanically ported by port.py */
s32 pp_road_node_walk_check(s32 node, s32 depth)
{
    {
        s32 i;
        if (node >= 0 && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 0 /*.type*/) != 0)
            {
                if ((pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/) >= 0 && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/) * 16u + 0 /*.type*/) == 0) || (pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 4 /*.prev*/) >= 0 && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 4 /*.prev*/) * 16u + 0 /*.type*/) == 0))
                    {
                        return 0;
                    }
            }
        pp_st_s32(0x80143A88u + (u32)depth * 4u, node);
        for (i = 0; i < depth; i++)
            {
                if (node == pp_ld_s32(0x80143A88u + (u32)i * 4u))
                    {
                        return 0;
                    }
            }
        return 1;
    }
}

/* physics_velocity_clamp @ 0x800B9A0C: mechanically ported by port.py */
s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth)
{
    {
        s32 i;
        s16 best;
        if (!pp_road_node_walk_check(node, depth))
            {
                return 0;
            }
        if (node < 0)
            {
                for (i = 1; i < pp_ld_s16(0x80151CE8u + 0 * 80u + 8 /*.count*/); i++)
                    {
                        if (pos < pp_ld_s16(0x80151CE8u + (u32)i * 80u + 46 /*.start*/))
                            {
                                break;
                            }
                    }
                pp_st_s32(out, i - 1);
                return 1;
            }
        best = -1;
        for (i = 0; i < pp_ld_s16(0x80151CE8u + 0 * 80u + 8 /*.count*/); i++)
            {
                if (pp_ld_s16(0x80151CE8u + (u32)i * 80u + 56 /*.nodeStart*/ + (u32)node * 2u) >= 0 && (best < 0 || best < pp_ld_s16(0x80151CE8u + (u32)i * 80u + 56 /*.nodeStart*/ + (u32)node * 2u)) && pos >= pp_ld_s16(0x80151CE8u + (u32)i * 80u + 56 /*.nodeStart*/ + (u32)node * 2u))
                    {
                        pp_st_s32(out, i);
                        best = pp_ld_s16(0x80151CE8u + (u32)i * 80u + 56 /*.nodeStart*/ + (u32)node * 2u);
                    }
            }
        if (best >= 0)
            {
                return 1;
            }
        return pp_physics_velocity_clamp(pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/), pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/), out, depth + 1);
    }
}

PPRet pp_thunk_physics_velocity_clamp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_physics_velocity_clamp((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_physics_velocity_clamp = { "physics_velocity_clamp", 0x800B9A0Cu, "iiii", 'i', 32, pp_thunk_physics_velocity_clamp, 'g' };
