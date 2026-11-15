/* GENERATED FILE — build output of tools/port2/loop/gen.py. DO NOT EDIT.
 *   function : func_800B9740
 *   ROM addr : 0x800B9740   size: 408 bytes   batch: wave2/loop
 *   source   : SFRush2049-decomp/cloud/work/frontier/w3c/func_800B9740/best.c:func_800B9740 (attempt candidate, NOT byte-matched; sliced)
 *   generator: port.py 1.1 (c17a3b7533) via tools/port2 pre-pass
 * Bar: behavioural identity with the ROM (gamecore/wave2/loop/test.sh oracle).
 * Hand fixes go in gamecore/wave2/loop/overrides/func_800B9740.c. */
#include "pp_rt.h"

void pp_func_800B9740(void);

/* func_800B9740 @ 0x800B9740: mechanically ported by port.py */
void pp_func_800B9740(void)
{
    {
        s32 i;
        s32 j;
        s32 axis;
        s32 eligible;
        u32 range;
        u32 vertex;
        pp_st_s16((0x801407D4u + (u32)(0) * 2u), pp_st_s16((0x801407D4u + (u32)(1) * 2u), pp_st_s16((0x801407D4u + (u32)(2) * 2u), ((s16)(32767)))));
        pp_st_s16((0x801407B4u + (u32)(0) * 2u), pp_st_s16((0x801407B4u + (u32)(1) * 2u), pp_st_s16((0x801407B4u + (u32)(2) * 2u), ((s16)((-32767))))));
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_u16(0x801527A4u)))); (i++))
            {
                if ((i < ((s32)(pp_ld_u16((0x801407F0u + 0 /*VertexSelection.primary_count*/))))))
                    {
                        (eligible = (s32)(1));
                    }
                else
                    {
                        (eligible = (s32)(0));
                        (vertex = (u32)(((u32)(pp_ld_u32(0x801409E8u)) + (u32)(i) * 6u)));
                        (range = (u32)(pp_ld_u32((0x801407F0u + 12 /*VertexSelection.ranges*/))));
                        for ((j = (s32)(0)); (j < ((s32)(pp_ld_u8((0x801407F0u + 8 /*VertexSelection.range_count*/))))); ((j++), ({ u32 _o = range; range += 16u; _o; })))
                            {
                                if ((((vertex >= pp_ld_u32((range + 12 /*VertexRange.points*/))) && (vertex < ((u32)(pp_ld_u32((range + 12 /*VertexRange.points*/))) + (u32)(((s32)(pp_ld_u16((range + 10 /*VertexRange.count*/))))) * 6u))) && (((s32)(pp_ld_u8((range + 0 /*VertexRange.kind*/)))) == 1)))
                                    (eligible = (s32)(1));
                            }
                    }
                if ((eligible == 1))
                    {
                        (vertex = (u32)(((u32)(pp_ld_u32(0x801409E8u)) + (u32)(i) * 6u)));
                        for ((axis = (s32)(0)); (axis < 3); (axis++))
                            {
                                pp_st_s16((0x801407D4u + (u32)(axis) * 2u), ((s16)(((((s32)(pp_ld_s16((0x801407D4u + (u32)(axis) * 2u)))) < ((s32)(pp_ld_s16((vertex + (u32)(axis) * 2u))))) ? ((s32)(pp_ld_s16((0x801407D4u + (u32)(axis) * 2u)))) : ((s32)(pp_ld_s16((vertex + (u32)(axis) * 2u))))))));
                                pp_st_s16((0x801407B4u + (u32)(axis) * 2u), ((s16)(((((s32)(pp_ld_s16((vertex + (u32)(axis) * 2u)))) < ((s32)(pp_ld_s16((0x801407B4u + (u32)(axis) * 2u))))) ? ((s32)(pp_ld_s16((0x801407B4u + (u32)(axis) * 2u)))) : ((s32)(pp_ld_s16((vertex + (u32)(axis) * 2u))))))));
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800B9740(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B9740();
    return r;
}
const PPPortInfo pp_info_func_800B9740 = { "func_800B9740", 0x800B9740u, "", 'v', 32, pp_thunk_func_800B9740, 'g' };
