/*
 * path_walk_next — walks forward along the road nodes, summing the distance.
 *
 * Starting at node with position pos, it adds pos to *dist and moves to the
 * next node (descriptor +1, position +2) until the node is negative, where it
 * stores pos in *outNode and returns 1. It returns 0 when road_node_walk_check
 * reports a loop. depth counts the nodes walked; *dist is set to 0 on the
 * first call. This file holds a private copy of road_node_walk_check.
 *
 * ROM: 0x800D2DCC (200 bytes)  path_walk_next
 * ROM: 0x800B98D8 (308 bytes)  road_node_walk_check
 */
#include "pp_rt.h"

static s32 pp_road_node_walk_check(s32 node, s32 depth);
s32 pp_path_walk_next(s32 node, s32 pos, u32 outNode, u32 dist, s32 depth);

static /* road_node_walk_check @ 0x800B98D8 */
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

/* time_of_day_select @ 0x800D2DCC */
s32 pp_path_walk_next(s32 node, s32 pos, u32 outNode, u32 dist, s32 depth)
{
    {
        if (!pp_road_node_walk_check(node, depth))
            {
                return 0;
            }
        if (depth == 0)
            {
                pp_st_s32(dist, 0);
            }
        if (node < 0)
            {
                pp_st_s32(outNode, pos);
                return 1;
            }
        pp_st_s32(dist, pp_ld_s32(dist) + pos);
        return pp_path_walk_next(pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/), pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/), outNode, dist, depth + 1);
    }
}

PPRet pp_thunk_path_walk_next(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_path_walk_next((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, (s32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_path_walk_next = { "path_walk_next", 0x800D2DCCu, "iiiii", 'i', 32, pp_thunk_path_walk_next, 'g' };
