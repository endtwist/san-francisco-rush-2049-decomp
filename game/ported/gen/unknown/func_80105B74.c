/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80105B74
 *   ROM addr : 0x80105B74   size: 564 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80105B74.c (byte-matched; lock src/blob/func_80105B74.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80105B74.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_80105B74(s32 arg0);

/* func_80105B74 @ 0x80105B74: mechanically ported by port.py */
s32 pp_func_80105B74(s32 arg0)
{
    PP_FRAME(_fp, 16);
    {
        s32 k;
        s16 i;
        s16 j;
        s16 idx;
        s16 num;
        for ((k = (s32)(0)); (k < 4); (k++))
            {
                ((s32)pp_call_i(0x800D2128u, "fii", "func_800D2128", 3, pp_af((((((s32)(pp_ld_s8(((0x80152818u + (u32)(k) * 952u) + 239 /*.finished*/)))) == 1)) ? pp_ld_f32(((0x80152818u + (u32)(k) * 952u) + 240 /*.time*/)) : pp_ld_f32(0x801543CCu))), pp_ai((u32)((0x801439D8u + (u32)(k) * 8u))), pp_ai((u32)(((u8)(102))))));
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 6); (i++))
            {
                pp_st_s8((0x80142DB4u + (u32)(i) * 1u), ((s8)((-1))));
            }
        (num = (s16)(((s16)(pp_ld_s8(0x80152744u)))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num))); (i++))
            {
                (idx = (s16)(((s16)(0))));
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < ((s32)(num))); (j++))
                    {
                        (idx = (s16)(pp_ld_s16(((0x8014A250u + (u32)(j) * 2056u) + 1990 /*.slot*/))));
                        if ((((s32)(i)) == ((s32)(pp_ld_s8(((0x80152818u + (u32)(idx) * 952u) + 238 /*.place*/))))))
                            {
                                break;
                            }
                    }
                pp_st_s16(((_fp + 0) + (u32)(i) * 2u), idx);
            }
        (i = (s16)(((s16)(0))));
        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < ((s32)(pp_ld_s16(0x80153FD2u)))); (j++))
            {
                pp_st_s8((0x80142DB4u + (u32)(((((s32)(num)) - ((s32)(j))) - 1)) * 1u), ((s8)(pp_ld_u8(((0x8014A118u + (u32)(j) * 76u) + 0 /*.slot*/)))));
            }
        for (; (((s32)(i)) < ((s32)(num))); (i++))
            {
                (idx = (s16)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u))));
                if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(idx) * 2056u) + 1996 /*.active*/)))) == 1))
                    {
                        pp_st_s8((0x80142DB4u + (u32)(((((s32)(num)) - ((s32)((j++)))) - 1)) * 1u), ((s8)(idx)));
                    }
                if ((((s32)(j)) == ((s32)(num))))
                    {
                        break;
                    }
            }
        pp_st_s16(0x80142D70u, ((s16)(1)));
        return 1;
    }
}

PPRet pp_thunk_func_80105B74(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80105B74((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80105B74 = { "func_80105B74", 0x80105B74u, "i", 'i', 32, pp_thunk_func_80105B74, 'g' };
