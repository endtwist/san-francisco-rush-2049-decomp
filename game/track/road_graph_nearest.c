/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : road_graph_nearest
 *   ROM addr : 0x800B9B64   size: 516 bytes   image: game (0x80086A50)
 *   subsystem: multiplayer
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/road_graph_nearest.c (see docs/058). */
#include "pp_rt.h"

void pp_road_graph_nearest(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx);

/* road_graph_nearest @ 0x800B9B64: mechanically ported by port.py */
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

PPRet pp_thunk_road_graph_nearest(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_graph_nearest((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_road_graph_nearest = { "road_graph_nearest", 0x800B9B64u, "iiiii", 'v', 32, pp_thunk_road_graph_nearest, 'g' };
