/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D2FA8
 *   ROM addr : 0x800D2FA8   size: 1160 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800D2FA8.c (byte-matched; lock src/blob/func_800D2FA8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D2FA8.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800D2FA8(s32 node, s32 pos, u32 outNode, u32 outPos, s32 stopAtTyped, s32 depth);

/* func_800D2FA8 @ 0x800D2FA8: mechanically ported by port.py */
s32 pp_func_800D2FA8(s32 node, s32 pos, u32 outNode, u32 outPos, s32 stopAtTyped, s32 depth)
{
    PP_FRAME(_fp, 32);
    {
        s32 i;
        s32 unused0;
        s32 unused1;
        s32 v;
        if ((depth == 0))
            {
                pp_st_s32(outNode, node);
                pp_st_s32(outPos, pos);
            }
        pp_st_s32((0x80124F88u + (u32)(depth) * 4u), node);
        for ((i = (s32)(0)); (i < depth); (i++))
            {
                if ((node == pp_ld_s32((0x80124F88u + (u32)(i) * 4u))))
                    {
                        return 0;
                    }
            }
        (v = (s32)(((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/))))));
        if ((v == ((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 4 /*.prev*/))))))
            {
                if ((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/)))) < ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 6 /*.prevPos*/))))))
                    {
                        (v = (s32)(((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 6 /*.prevPos*/)))) - ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/))))) + 1)));
                        pp_st_s32(outPos, (((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/)))) + pp_div_s32((pos * v), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 10 /*.numPoints*/)))))));
                    }
                else
                    {
                        if ((v != (-1)))
                            {
                                return 0;
                            }
                        (v = (s32)(((((((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 6 /*.prevPos*/)))) - ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*.last*/))) * 80u) + 46 /*.start*/))))) + ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))) - ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/))))) + 1)));
                        pp_st_s32(outPos, (((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 2 /*.nextPos*/)))) + pp_div_s32((pos * v), ((s32)(pp_ld_u16(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 10 /*.numPoints*/)))))));
                        if ((pp_ld_s32(outPos) >= ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))))
                            {
                                pp_st_s32(outPos, ((pp_ld_s32(outPos) + ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*.last*/))) * 80u) + 46 /*.start*/))))) - ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))));
                            }
                    }
                pp_st_s32(outNode, ((s32)(pp_ld_s8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(node) * 16u) + 1 /*.next*/)))));
                if (((pp_ld_s32(outNode) < 0) || ((stopAtTyped && (((s32)(pp_ld_u8(((pp_ld_u32((0x801407F0u + 12 /*.nodes*/)) + (u32)(pp_ld_s32(outNode)) * 16u) + 0 /*.type*/)))) != 0)))))
                    {
                        return 1;
                    }
                return pp_func_800D2FA8(pp_ld_s32(outNode), pp_ld_s32(outPos), outNode, outPos, stopAtTyped, (depth + 1));
            }
        if ((!((s32)pp_call_i(0x800D2DCCu, "iiiii", "time_of_day_select", 5, pp_ai((u32)(node)), pp_ai((u32)(pos)), pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 0))), pp_ai((u32)(0))))))
            {
                return 0;
            }
        if ((!((s32)pp_call_i(0x800D2E94u, "iiiiiii", "minimap_render", 7, pp_ai((u32)(node)), pp_ai((u32)(pos)), pp_ai((u32)((_fp + 16))), pp_ai((u32)((_fp + 20))), pp_ai((u32)((_fp + 4))), pp_ai((u32)(stopAtTyped)), pp_ai((u32)(0))))))
            {
                return 0;
            }
        if ((!((s32)pp_call_i(0x800D2DCCu, "iiiii", "time_of_day_select", 5, pp_ai((u32)(pp_ld_s32((_fp + 16)))), pp_ai((u32)(pp_ld_s32((_fp + 20)))), pp_ai((u32)((_fp + 24))), pp_ai((u32)((_fp + 8))), pp_ai((u32)(0))))))
            {
                return 0;
            }
        if ((pp_ld_s32((_fp + 24)) < pp_ld_s32((_fp + 12))))
            {
                (v = (s32)((((pp_ld_s32((_fp + 24)) + ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))) - pp_ld_s32((_fp + 12))) - ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*.last*/))) * 80u) + 46 /*.start*/)))))));
                if (((pp_ld_s32((_fp + 12)) - pp_ld_s32((_fp + 24))) < v))
                    {
                        pp_st_s32((_fp + 0), ((pp_ld_s32((_fp + 0)) + pp_ld_s32((_fp + 12))) - pp_ld_s32((_fp + 24))));
                        pp_st_s32((_fp + 12), pp_ld_s32((_fp + 24)));
                    }
                else
                    {
                        pp_st_s32((_fp + 8), (pp_ld_s32((_fp + 8)) + v));
                    }
            }
        else
            if (((pp_ld_s32((_fp + 24)) - pp_ld_s32((_fp + 12))) > ((pp_ld_s32((_fp + 12)) + ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))) - pp_ld_s32((_fp + 24)))))
                {
                    pp_st_s32((_fp + 0), (((pp_ld_s32((_fp + 0)) + pp_ld_s32((_fp + 12))) + ((s32)(pp_ld_u16((0x801407F0u + 0 /*.numPoints*/))))) - pp_ld_s32((_fp + 24))));
                    pp_st_s32((_fp + 12), pp_ld_s32((_fp + 24)));
                }
            else
                {
                    pp_st_s32((_fp + 8), ((pp_ld_s32((_fp + 8)) + pp_ld_s32((_fp + 24))) - pp_ld_s32((_fp + 12))));
                }
        pp_st_s32((_fp + 4), (pp_ld_s32((_fp + 4)) + pp_ld_s32((_fp + 0))));
        pp_call_v(0x800D2CDCu, "iiiii", "split_time_display", 5, pp_ai((u32)(pp_ld_s32((_fp + 16)))), pp_ai((u32)(pp_ld_s32((_fp + 20)))), pp_ai((u32)((pp_ld_s32((_fp + 8)) - pp_div_s32((pp_ld_s32((_fp + 0)) * pp_ld_s32((_fp + 8))), pp_ld_s32((_fp + 4)))))), pp_ai((u32)(outNode)), pp_ai((u32)(outPos)));
        return 1;
    }
}

PPRet pp_thunk_func_800D2FA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800D2FA8((s32)a[0].v.i, (s32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (s32)a[4].v.i, (s32)a[5].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D2FA8 = { "func_800D2FA8", 0x800D2FA8u, "iiiiii", 'i', 32, pp_thunk_func_800D2FA8, 'g' };
