/*
 * path_walk_prev — walks backward along the road nodes, summing the distance.
 *
 * Starting at node with position pos, it adds the distance to the start of each
 * node (the node's point count at descriptor +10 minus pos) to *dist and moves
 * to the previous node (descriptor +4, position +6). It stops, storing the node
 * and position in outNode and outPos and returning 1, at a negative node or,
 * when stopAtTyped is set, at a node whose type is not 0. It returns 0 when
 * road_node_walk_check reports a loop. depth counts the nodes walked; *dist is
 * set to 0 on the first call. This file holds a private copy of
 * road_node_walk_check.
 *
 * ROM: 0x800D2E94 (276 bytes)  path_walk_prev
 * ROM: 0x800B98D8 (308 bytes)  road_node_walk_check
 */
#include "pp_rt.h"

static s32 pp_road_node_walk_check(s32 node, s32 depth);
s32 pp_path_walk_prev(s32 node, s32 pos, u32 outNode, u32 outPos, u32 dist, s32 stopAtTyped, s32 depth);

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

/* minimap_render @ 0x800D2E94 */
s32 pp_path_walk_prev(s32 node, s32 pos, u32 outNode, u32 outPos, u32 dist, s32 stopAtTyped, s32 depth)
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
        if (node < 0 || (stopAtTyped && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 0 /*.type*/) != 0))
            {
                pp_st_s32(outNode, node);
                pp_st_s32(outPos, pos);
                return 1;
            }
        pp_st_s32(dist, pp_ld_s32(dist) + (pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 10 /*.numPoints*/) - pos));
        return pp_path_walk_prev(pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 4 /*.prev*/), pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 6 /*.prevPos*/), outNode, outPos, dist, stopAtTyped, depth + 1);
    }
}

PPRet pp_thunk_path_walk_prev(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_path_walk_prev((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i, (s32)a[5].v.i, (s32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_path_walk_prev = { "path_walk_prev", 0x800D2E94u, "iiiiiii", 'i', 32, pp_thunk_path_walk_prev, 'g' };
