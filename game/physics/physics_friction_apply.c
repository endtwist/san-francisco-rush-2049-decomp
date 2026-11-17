/*
 * physics_friction_apply — links the road-node graph and assigns each node its route section.
 *
 * The road graph at 0x801407F0 has 16-byte nodes (type, next, nextPos, prev,
 * prevPos, section, point count, point list). For each node that is not type 2, the
 * nearest point (among the plain road points and the points of the other nodes,
 * skipping nodes that already link to it) to its first point gives its
 * "next" node and position and the nearest to its last point gives "prev"; type 2
 * nodes get next -1 and prev -1. A second pass then stores in each node's section
 * byte the route section found by following the links (road_node_section_find), or
 * -1.
 * The file carries file-local copies of road_node_walk_check, road_graph_nearest and
 * physics_velocity_clamp.
 *
 * ROM: 0x800B9D68 (504 bytes)
 */
#include "pp_rt.h"

static s32 pp_road_node_walk_check(s32 node, s32 depth);
static void pp_road_graph_nearest(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx);
void pp_physics_friction_apply(void);
static s32 pp_physics_velocity_clamp(s32 node, s32 pos, u32 out, s32 depth);

static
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

static
void pp_road_graph_nearest(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx)
{
    {
        f32 best;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 d;
        s32 i;
        s32 j;
        best = pp_ld_f32(0x80123DF8u);
        pp_st_s32(outNode, -1);
        for (i = 0; i < pp_ld_u16(0x801407F0u + 0 /*.numPoints*/); i++)
            {
                dx = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.points*/) + (u32)i * 6u + 0 /*.x*/) - pp_ld_s16(pos + 0 /*.x*/));
                dy = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.points*/) + (u32)i * 6u + 2 /*.y*/) - pp_ld_s16(pos + 2 /*.y*/));
                dz = (f32)(pp_ld_s16(pp_ld_u32(0x801407F0u + 4 /*.points*/) + (u32)i * 6u + 4 /*.z*/) - pp_ld_s16(pos + 4 /*.z*/));
                d = (dx * dx + dy * dy) + dz * dz;
                if (d < best)
                    {
                        best = d;
                        pp_st_s32(outIdx, i);
                    }
            }
        for (j = 0; j < pp_ld_u8(0x801407F0u + 8 /*.numNodes*/); j++)
            {
                if (j == skip)
                    {
                        continue;
                    }
                if (atStart && j < skip && pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 1 /*.next*/) == skip && pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 2 /*.nextPos*/) == 0)
                    {
                        continue;
                    }
                if (!atStart && j < skip && pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 4 /*.prev*/) == skip && pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 6 /*.prevPos*/) + 1 == pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)skip * 16u + 10 /*.numPoints*/))
                    {
                        continue;
                    }
                for (i = 0; i < pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 10 /*.numPoints*/); i++)
                    {
                        dx = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 12 /*.points*/) + (u32)i * 6u + 0 /*.x*/) - pp_ld_s16(pos + 0 /*.x*/));
                        dy = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 12 /*.points*/) + (u32)i * 6u + 2 /*.y*/) - pp_ld_s16(pos + 2 /*.y*/));
                        dz = (f32)(pp_ld_s16(pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)j * 16u + 12 /*.points*/) + (u32)i * 6u + 4 /*.z*/) - pp_ld_s16(pos + 4 /*.z*/));
                        d = (dx * dx + dy * dy) + dz * dz;
                        if (d < best)
                            {
                                pp_st_s32(outIdx, i);
                                pp_st_s32(outNode, j);
                                best = d;
                            }
                    }
            }
    }
}

void pp_physics_friction_apply(void)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        for (i = 0; i < pp_ld_u8(0x801407F0u + 8 /*.numNodes*/); i++)
            {
                if (pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 0 /*.type*/) == 2)
                    {
                        pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 1 /*.next*/, -1);
                        pp_st_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 2 /*.nextPos*/, 0);
                        pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 4 /*.prev*/, -1);
                        pp_st_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 6 /*.prevPos*/, 1);
                    }
                else
                    {
                        pp_road_graph_nearest(i, 1, _fp + 4, pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 12 /*.points*/), _fp + 8);
                        pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 1 /*.next*/, (s8)pp_ld_s32(_fp + 4));
                        pp_st_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 2 /*.nextPos*/, (u16)pp_ld_s32(_fp + 8));
                        pp_road_graph_nearest(i, 0, _fp + 4, (u32)(pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 10 /*.numPoints*/) - 1) * 6u + pp_ld_u32(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 12 /*.points*/), _fp + 8);
                        pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 4 /*.prev*/, (s8)pp_ld_s32(_fp + 4));
                        pp_st_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 6 /*.prevPos*/, (u16)pp_ld_s32(_fp + 8));
                    }
            }
        for (i = 0; i < pp_ld_u8(0x801407F0u + 8 /*.numNodes*/); i++)
            {
                if (pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 0 /*.type*/) == 2)
                    {
                        pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 8 /*.section*/, -1);
                    }
                else
                    if (!pp_physics_velocity_clamp(i, 0, _fp + 0, 0))
                        {
                            pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 8 /*.section*/, -1);
                        }
                    else
                        {
                            pp_st_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)i * 16u + 8 /*.section*/, (s8)pp_ld_s32(_fp + 0));
                        }
            }
    }
}

PPRet pp_thunk_physics_friction_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_physics_friction_apply();
    return r;
}
const PPPortInfo pp_info_physics_friction_apply = { "physics_friction_apply", 0x800B9D68u, "", 'v', 32, pp_thunk_physics_friction_apply, 'g' };

static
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
