/*
 * road_node_walk_check — checks that a chain of road nodes does not loop back.
 *
 * node is a node index and depth the length of the chain so far. It returns 0
 * at once for a negative node, for a node of type 0, or for a node whose next
 * node fails the type test. Otherwise it records the node in the visited list at
 * 0x80143A88[depth] and returns 0 when that node already appears among the
 * first depth entries, 1 when it does not.
 *
 * ROM: 0x800B98D8 (308 bytes)
 */
#include "pp_rt.h"

s32 pp_road_node_walk_check(s32 node, s32 depth);

/* road_node_walk_check @ 0x800B98D8 */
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

PPRet pp_thunk_road_node_walk_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_road_node_walk_check((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_road_node_walk_check = { "road_node_walk_check", 0x800B98D8u, "ii", 'i', 32, pp_thunk_road_node_walk_check, 'g' };
