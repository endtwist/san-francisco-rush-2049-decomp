/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F1D04
 *   ROM addr : 0x800F1D04   size: 888 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F1D04.c (byte-matched; lock src/blob/func_800F1D04.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F1D04.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_800F1D04(u32 name);

/* func_800F1D04 @ 0x800F1D04: mechanically ported by port.py */
s16 pp_func_800F1D04(u32 name)
{
    PP_FRAME(_fp, 40);
    {
        s16 i;
        s16 j;
        s16 k;
        s16 oldest;
        s16 best;
        s32 slot;
        u32 victim;
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                ({ u32 _t1 = (0x80151A78u + (u32)(i) * 2u); u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; });
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                if ((((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)((0x80151968u + (u32)(i) * 13u))), pp_ai((u32)(name)))) == 0))
                    {
                        pp_st_u16((0x80151A78u + (u32)(i) * 2u), ((u16)(0)));
                        return i;
                    }
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                if ((((s32)(pp_ld_u8(((0x80151968u + (u32)(i) * 13u) + (u32)(0) * 1u)))) == 0))
                    {
                        pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((0x80151968u + (u32)(i) * 13u))), pp_ai((u32)(name)));
                        pp_st_u16((0x80151A78u + (u32)(i) * 2u), ((u16)(0)));
                        return i;
                    }
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                pp_st_s16(((_fp + 0) + (u32)(i) * 2u), ((s16)(0)));
            }
        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 12); (j++))
            {
                for ((k = (s16)(((s16)(0)))); (((s32)(k)) < 3); (k++))
                    {
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 5); (i++))
                            {
                                (slot = (s32)(pp_ld_s32((((0x80151690u + (u32)(j) * 60u) + (u32)(k) * 20u) + (u32)(i) * 4u))));
                                if (((slot >= 0) && (slot < 20)))
                                    {
                                        ({ u32 _t2 = ((_fp + 0) + (u32)(slot) * 2u); s16 _o = pp_ld_s16(_t2); s16 _n = (s16)(_o + 1); pp_st_s16(_t2, _n); _o; });
                                    }
                            }
                    }
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                if ((((s32)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u)))) == 0))
                    {
                        pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((0x80151968u + (u32)(i) * 13u))), pp_ai((u32)(name)));
                        pp_st_u16((0x80151A78u + (u32)(i) * 2u), ((u16)(0)));
                        return i;
                    }
            }
        (oldest = (s16)(((s16)(0))));
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 20); (i++))
            {
                if ((((s32)(oldest)) < ((s32)(pp_ld_u16((0x80151A78u + (u32)(i) * 2u))))))
                    {
                        (oldest = (s16)(((s16)(pp_ld_u16((0x80151A78u + (u32)(i) * 2u))))));
                        (best = (s16)(i));
                    }
            }
        (victim = (u32)(((u32)(best))));
        for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 12); (j++))
            {
                for ((k = (s16)(((s16)(0)))); (((s32)(k)) < 3); (k++))
                    {
                        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < 5); (i++))
                            {
                                if ((((u32)(pp_ld_s32((((0x80151690u + (u32)(j) * 60u) + (u32)(k) * 20u) + (u32)(i) * 4u)))) == victim))
                                    {
                                        pp_st_s32((((0x80151690u + (u32)(j) * 60u) + (u32)(k) * 20u) + (u32)(i) * 4u), (-1));
                                    }
                            }
                    }
            }
        pp_call_i(0x800A473Cu, "ii", "func_800A473C", 2, pp_ai((u32)((0x80151968u + (u32)(best) * 13u))), pp_ai((u32)(name)));
        pp_st_u16((0x80151A78u + (u32)(best) * 2u), ((u16)(0)));
        return best;
    }
}

PPRet pp_thunk_func_800F1D04(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800F1D04((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F1D04 = { "func_800F1D04", 0x800F1D04u, "i", 'i', 16, pp_thunk_func_800F1D04, 'g' };
