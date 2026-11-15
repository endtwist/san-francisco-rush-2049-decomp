/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B9B64
 *   ROM addr : 0x800B9B64   size: 516 bytes   image: game (0x80086A50)
 *   subsystem: multiplayer
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B9B64.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B9B64(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx);

/* func_800B9B64 @ 0x800B9B64: mechanically ported by port.py */
void pp_func_800B9B64(s32 skip, s32 atStart, u32 outNode, u32 pos, u32 outIdx)
{
    {
        f32 best;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 d;
        s32 i;
        s32 j;
        (best = (f32)(pp_ld_f32(0x80123DF8u)));
        pp_st_s32(outNode, (-1));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))); (i++))
            {
                (dx = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.x*/)))) - ((s32)(pp_ld_s16((pos + 0 /*.x*/)))))))));
                (dy = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 2 /*.y*/)))) - ((s32)(pp_ld_s16((pos + 2 /*.y*/)))))))));
                (dz = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 4 /*.z*/)))) - ((s32)(pp_ld_s16((pos + 4 /*.z*/)))))))));
                (d = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                if ((d < best))
                    {
                        (best = (f32)(d));
                        pp_st_s32(outIdx, i);
                    }
            }
        for ((j = (s32)(0)); (j < ((s32)(pp_ld_u8((0x801407F0u + 8 /*.numNodes*/))))); (j++))
            {
                if ((j == skip))
                    {
                        continue;
                    }
                if ((((atStart && (j < skip)) && (((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 1 /*.next*/)))) == skip)) && (((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 2 /*.nextPos*/)))) == 0)))
                    {
                        continue;
                    }
                if (((((!atStart) && (j < skip)) && (((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 4 /*.prev*/)))) == skip)) && ((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 6 /*.prevPos*/)))) + 1) == ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(skip) * 16u) + 10 /*.numPoints*/)))))))
                    {
                        continue;
                    }
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 10 /*.numPoints*/))))); (i++))
                    {
                        (dx = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 0 /*.x*/)))) - ((s32)(pp_ld_s16((pos + 0 /*.x*/)))))))));
                        (dy = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 2 /*.y*/)))) - ((s32)(pp_ld_s16((pos + 2 /*.y*/)))))))));
                        (dz = (f32)(((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(j) * 16u) + 12 /*.points*/)) + (u32)(i) * 6u) + 4 /*.z*/)))) - ((s32)(pp_ld_s16((pos + 4 /*.z*/)))))))));
                        (d = (f32)((((dx * dx) + (dy * dy)) + (dz * dz))));
                        if ((d < best))
                            {
                                pp_st_s32(outIdx, i);
                                pp_st_s32(outNode, j);
                                (best = (f32)(d));
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800B9B64(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B9B64((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B9B64 = { "func_800B9B64", 0x800B9B64u, "iiiii", 'v', 32, pp_thunk_func_800B9B64, 'g' };
