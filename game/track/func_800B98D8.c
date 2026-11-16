/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B98D8
 *   ROM addr : 0x800B98D8   size: 308 bytes   image: game (0x80086A50)
 *   subsystem: multiplayer
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_path_graph_links/group.c (byte-matched; lock src/blob/groups/frontier_path_graph_links/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B98D8.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800B98D8(s32 node, s32 depth);

/* func_800B98D8 @ 0x800B98D8: mechanically ported by port.py */
s32 pp_func_800B98D8(s32 node, s32 depth)
{
    {
        s32 i;
        if (((node >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 0 /*.type*/)))) != 0)))
            {
                if (((((((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/)))) >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/))) * 16u) + 0 /*.type*/)))) == 0))) || (((((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 4 /*.prev*/)))) >= 0) && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 4 /*.prev*/))) * 16u) + 0 /*.type*/)))) == 0)))))
                    {
                        return 0;
                    }
            }
        pp_st_s32((0x80143A88u + (u32)(depth) * 4u), node);
        for ((i = (s32)(0)); (i < depth); (i++))
            {
                if ((node == pp_ld_s32((0x80143A88u + (u32)(i) * 4u))))
                    {
                        return 0;
                    }
            }
        return 1;
    }
}

PPRet pp_thunk_func_800B98D8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800B98D8((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B98D8 = { "func_800B98D8", 0x800B98D8u, "ii", 'i', 32, pp_thunk_func_800B98D8, 'g' };
