/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F2888
 *   ROM addr : 0x800F2888   size: 416 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800F2888_grp/func_800F2888.c (byte-matched; lock src/blob/groups/func_800F2888_grp/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F2888.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F2888(void);

/* func_800F2888 @ 0x800F2888: mechanically ported by port.py */
void pp_func_800F2888(void)
{
    {
        s32 i;
        s32 j;
        s32 k;
        u32 profile;
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                (profile = (u32)(pp_ld_u32(((0x8014A118u + (u32)(i) * 76u) + 72 /*.profile*/))));
                if ((pp_ld_s32((pp_ld_u32(profile) + 8 /*.unk08*/)) == 0))
                    {
                        pp_st_s32((0x801424F0u + (u32)(i) * 4u), pp_ld_s32((0x801148D4u + (u32)(pp_ld_u8(((0x8014A118u + (u32)(i) * 76u) + 1 /*.active*/))) * 4u)));
                    }
                else
                    {
                        pp_st_s32((0x801424F0u + (u32)(i) * 4u), ((s32)(profile)));
                    }
                for ((j = (s32)(0)); (j < 3); (j++))
                    {
                        for ((k = (s32)(0)); (k < 5); (k++))
                            {
                                if ((((s32)(pp_ld_s8(((0x80151AC0u + (u32)(j) * 5u) + (u32)(k) * 1u)))) == i))
                                    {
                                        pp_st_s8((0x80143F18u + (u32)(i) * 1u), ((s8)(1)));
                                    }
                            }
                    }
                if ((((s32)(pp_ld_s8((0x80143F18u + (u32)(i) * 1u)))) == 0))
                    {
                        continue;
                    }
                if ((pp_ld_s32((pp_ld_u32(profile) + 8 /*.unk08*/)) == 0))
                    {
                        pp_st_s8((0x80143F18u + (u32)(i) * 1u), ((s8)(1)));
                        pp_st_s16((0x80144010u + (u32)(i) * 2u), ((s16)((-1))));
                        if ((((u32)(pp_ld_s32((0x801424F0u + (u32)(i) * 4u)))) == 4294967295u))
                            {
                                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)((0x80143A50u + (u32)(i) * 13u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(13)))));
                            }
                        else
                            {
                                pp_call_v(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((0x80143A50u + (u32)(i) * 13u))), pp_ai((u32)((0x80151968u + (u32)(pp_ld_s32((0x801424F0u + (u32)(i) * 4u))) * 13u))));
                            }
                        pp_st_s16((0x80144C40u + (u32)(i) * 2u), ((s16)(pp_call_i(0x80007C40u, "i", "strlen", 1, pp_ai((u32)(((u32)((0x80143A50u + (u32)(i) * 13u)))))))));
                    }
                else
                    {
                        pp_st_s8((0x80143F18u + (u32)(i) * 1u), ((s8)(0)));
                        pp_call_v(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((0x80143A50u + (u32)(i) * 13u))), pp_ai((u32)((pp_ld_u32(profile) + 20 /*.name*/))));
                    }
            }
    }
}

PPRet pp_thunk_func_800F2888(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F2888();
    return r;
}
const PPPortInfo pp_info_func_800F2888 = { "func_800F2888", 0x800F2888u, "", 'v', 32, pp_thunk_func_800F2888, 'g' };
