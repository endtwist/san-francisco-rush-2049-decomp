/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_branch_map
 *   ROM addr : 0x800D2FA8   size: 1160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D2FA8.c (byte-matched; lock src/blob/func_800D2FA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/race/race_branch_map.c (see docs/058). */
#include "pp_rt.h"

s32 pp_race_branch_map(s32 node, s32 pos, u32 outNode, u32 outPos, s32 stopAtTyped, s32 depth);

/* race_branch_map @ 0x800D2FA8: mechanically ported by port.py */
s32 pp_race_branch_map(s32 node, s32 pos, u32 outNode, u32 outPos, s32 stopAtTyped, s32 depth)
{
    PP_FRAME(_fp, 32);
    {
        s32 i;
        s32 unused0;
        s32 unused1;
        s32 v;
        if (depth == 0)
            {
                pp_st_s32(outNode, node);
                pp_st_s32(outPos, pos);
            }
        pp_st_s32(0x80124F88u + (u32)depth * 4u, node);
        for (i = 0; i < depth; i++)
            {
                if (node == pp_ld_s32(0x80124F88u + (u32)i * 4u))
                    {
                        return 0;
                    }
            }
        v = pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/);
        if (v == pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 4 /*.prev*/))
            {
                if (pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/) < pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 6 /*.prevPos*/))
                    {
                        v = pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 6 /*.prevPos*/) - pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/) + 1;
                        pp_st_s32(outPos, pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/) + pp_div_s32(pos * v, pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 10 /*.numPoints*/)));
                    }
                else
                    {
                        if (v != -1)
                            {
                                return 0;
                            }
                        v = pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 6 /*.prevPos*/) - pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*.last*/) * 80u + 46 /*.start*/) + pp_ld_u16(0x801407F0u + 0 /*.numPoints*/) - pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/) + 1;
                        pp_st_s32(outPos, pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 2 /*.nextPos*/) + pp_div_s32(pos * v, pp_ld_u16(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 10 /*.numPoints*/)));
                        if (pp_ld_s32(outPos) >= pp_ld_u16(0x801407F0u + 0 /*.numPoints*/))
                            {
                                pp_st_s32(outPos, pp_ld_s32(outPos) + pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*.last*/) * 80u + 46 /*.start*/) - pp_ld_u16(0x801407F0u + 0 /*.numPoints*/));
                            }
                    }
                pp_st_s32(outNode, pp_ld_s8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)node * 16u + 1 /*.next*/));
                if (pp_ld_s32(outNode) < 0 || (stopAtTyped && pp_ld_u8(pp_ld_u32(0x801407F0u + 12 /*.nodes*/) + (u32)pp_ld_s32(outNode) * 16u + 0 /*.type*/) != 0))
                    {
                        return 1;
                    }
                return pp_race_branch_map(pp_ld_s32(outNode), pp_ld_s32(outPos), outNode, outPos, stopAtTyped, depth + 1);
            }
        if (!(s32)pp_call_i(0x800D2DCCu, "iiiii", "path_walk_next", 5, pp_ai((u32)node), pp_ai((u32)pos), pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(0)))
            {
                return 0;
            }
        if (!(s32)pp_call_i(0x800D2E94u, "iiiiiii", "path_walk_prev", 7, pp_ai((u32)node), pp_ai((u32)pos), pp_ai(_fp + 16), pp_ai(_fp + 20), pp_ai(_fp + 4), pp_ai((u32)stopAtTyped), pp_ai(0)))
            {
                return 0;
            }
        if (!(s32)pp_call_i(0x800D2DCCu, "iiiii", "path_walk_next", 5, pp_ai((u32)pp_ld_s32(_fp + 16)), pp_ai((u32)pp_ld_s32(_fp + 20)), pp_ai(_fp + 24), pp_ai(_fp + 8), pp_ai(0)))
            {
                return 0;
            }
        if (pp_ld_s32(_fp + 24) < pp_ld_s32(_fp + 12))
            {
                v = pp_ld_s32(_fp + 24) + pp_ld_u16(0x801407F0u + 0 /*.numPoints*/) - pp_ld_s32(_fp + 12) - pp_ld_s16(0x80151CE8u + (u32)pp_ld_s16(0x80151CE8u + 0 * 80u + 2 /*.last*/) * 80u + 46 /*.start*/);
                if (pp_ld_s32(_fp + 12) - pp_ld_s32(_fp + 24) < v)
                    {
                        pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + pp_ld_s32(_fp + 12) - pp_ld_s32(_fp + 24));
                        pp_st_s32(_fp + 12, pp_ld_s32(_fp + 24));
                    }
                else
                    {
                        pp_st_s32(_fp + 8, pp_ld_s32(_fp + 8) + v);
                    }
            }
        else
            if (pp_ld_s32(_fp + 24) - pp_ld_s32(_fp + 12) > pp_ld_s32(_fp + 12) + pp_ld_u16(0x801407F0u + 0 /*.numPoints*/) - pp_ld_s32(_fp + 24))
                {
                    pp_st_s32(_fp + 0, pp_ld_s32(_fp + 0) + pp_ld_s32(_fp + 12) + pp_ld_u16(0x801407F0u + 0 /*.numPoints*/) - pp_ld_s32(_fp + 24));
                    pp_st_s32(_fp + 12, pp_ld_s32(_fp + 24));
                }
            else
                {
                    pp_st_s32(_fp + 8, pp_ld_s32(_fp + 8) + pp_ld_s32(_fp + 24) - pp_ld_s32(_fp + 12));
                }
        pp_st_s32(_fp + 4, pp_ld_s32(_fp + 4) + pp_ld_s32(_fp + 0));
        pp_call_v(0x800D2CDCu, "iiiii", "path_pos_retreat", 5, pp_ai((u32)pp_ld_s32(_fp + 16)), pp_ai((u32)pp_ld_s32(_fp + 20)), pp_ai((u32)(pp_ld_s32(_fp + 8) - pp_div_s32(pp_ld_s32(_fp + 0) * pp_ld_s32(_fp + 8), pp_ld_s32(_fp + 4)))), pp_ai(outNode), pp_ai(outPos));
        return 1;
    }
}

PPRet pp_thunk_race_branch_map(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_race_branch_map((s32)a[0].v.i, (s32)a[1].v.i, a[2].v.i, a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_race_branch_map = { "race_branch_map", 0x800D2FA8u, "iiiiii", 'i', 32, pp_thunk_race_branch_map, 'g' };
