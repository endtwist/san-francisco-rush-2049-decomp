/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : random_float
 *   ROM addr : 0x800FD9F8   size: 1424 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/random_float.c (byte-matched; lock src/blob/random_float.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/random_float.c (see docs/058). */
#include "pp_rt.h"

void pp_random_float(s32 arg0, u32 m, u32 m2, u32 dir, u32 pos);

/* random_float @ 0x800FD9F8: mechanically ported by port.py */
void pp_random_float(s32 arg0, u32 m, u32 m2, u32 dir, u32 pos)
{
    PP_FRAME(_fp, 64);
    {
        f32 mass;
        f32 scale;
        s32 behind;
        s32 flag;
        s32 beside;
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m + 1940 /*.RWR*/) + (u32)(0) * 4u)) - pp_ld_f32(((m2 + 40 /*.RWR*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m + 1940 /*.RWR*/) + (u32)(1) * 4u)) - pp_ld_f32(((m2 + 40 /*.RWR*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m + 1940 /*.RWR*/) + (u32)(2) * 4u)) - pp_ld_f32(((m2 + 40 /*.RWR*/) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((m2 + 4 /*.UV*/) + (u32)(0) * 12u))));
        (behind = (s32)(((((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) < pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(2) * 4u)))) && ((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) > pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(3) * 4u))))))));
        (beside = (s32)(((((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) < pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(1) * 4u)))) && ((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) > pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(0) * 4u))))))));
        if (((behind && beside) && ((s32)(pp_ld_s8((m + 1600 /*.unk640*/))))))
            {
                pp_call_v(0x800FD8DCu, "ii", "random_int", 2, pp_ai((u32)(m)), pp_ai((u32)(dir)));
                return;
            }
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m + 1928 /*.RWV*/) + (u32)(0) * 4u)) - pp_ld_f32(((m2 + 52 /*.RWV*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m + 1928 /*.RWV*/) + (u32)(1) * 4u)) - pp_ld_f32(((m2 + 52 /*.RWV*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m + 1928 /*.RWV*/) + (u32)(2) * 4u)) - pp_ld_f32(((m2 + 52 /*.RWV*/) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 36))), pp_ai((u32)(((m2 + 4 /*.UV*/) + (u32)(0) * 12u))));
        if ((behind && (!beside)))
            {
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((f32)(0x0.0p+0)));
            }
        else
            {
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(2) * 4u)) * 0x1.3880000000000p+11f));
                if ((pp_ld_f32((pos + (u32)(2) * 4u)) > 0x0.0p+0f))
                    {
                        if ((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) > (-0x1.f400000000000p+11f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (-0x1.f400000000000p+11f));
                            }
                        if (beside)
                            {
                                pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) - pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(2) * 4u))));
                                ({ u32 _t1 = ((_fp + 12) + (u32)(2) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)((0x1.3880000000000p+13f * fabsf(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))))))); });
                                if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))
                                    {
                                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)));
                                    }
                            }
                    }
                else
                    if ((pp_ld_f32((pos + (u32)(2) * 4u)) < 0x0.0p+0f))
                        {
                            if ((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) < 0x1.f400000000000p+11f))
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x1.f400000000000p+11f);
                                }
                            if (beside)
                                {
                                    pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) - pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(3) * 4u))));
                                    ({ u32 _t2 = ((_fp + 12) + (u32)(2) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)((0x1.3880000000000p+13f * fabsf(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))))))); });
                                    if ((pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) > pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))
                                        {
                                            pp_st_f32(((_fp + 0) + (u32)(2) * 4u), pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)));
                                        }
                                }
                        }
            }
        if ((beside && (!behind)))
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((f32)(0x0.0p+0)));
            }
        else
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(0) * 4u)) * 0x1.3880000000000p+11f));
                if ((pp_ld_f32((pos + (u32)(0) * 4u)) > 0x0.0p+0f))
                    {
                        if ((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) > (-0x1.f400000000000p+11f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (-0x1.f400000000000p+11f));
                            }
                        if (behind)
                            {
                                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) - pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(1) * 4u))));
                                ({ u32 _t3 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)((0x1.3880000000000p+14f * fabsf(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))))); });
                                if ((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) < pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))))
                                    {
                                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)));
                                    }
                            }
                    }
                else
                    if ((pp_ld_f32((pos + (u32)(0) * 4u)) < 0x0.0p+0f))
                        {
                            if ((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) < 0x1.f400000000000p+11f))
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), 0x1.f400000000000p+11f);
                                }
                            if (behind)
                                {
                                    pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) - pp_ld_f32(((pp_ld_u32((m2 + 0 /*.body*/)) + 0 /*.BODYR*/) + (u32)(0) * 4u))));
                                    ({ u32 _t4 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)((0x1.3880000000000p+14f * fabsf(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))))); });
                                    if ((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) > pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))))
                                        {
                                            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)));
                                        }
                                }
                        }
            }
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(1) * 4u)) * 0x1.9000000000000p+6f));
        (mass = (f32)((((pp_ld_f32((m + 1476 /*.mass*/)) + pp_ld_f32((pp_ld_u32((m2 + 0 /*.body*/)) + 28 /*.mass*/)))) * 0x1.0000000000000p-1f)));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((m2 + 4 /*.UV*/) + (u32)(0) * 12u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((m + 1952 /*.UV*/) + (u32)(0) * 12u))));
        (scale = (f32)((pp_ld_f32((pp_ld_u32((m2 + 0 /*.body*/)) + 28 /*.mass*/)) / mass)));
        ({ u32 _t5 = ((_fp + 48) + (u32)(0) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)(scale))); });
        ({ u32 _t6 = ((_fp + 48) + (u32)(1) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) * (f32)(scale))); });
        ({ u32 _t7 = ((_fp + 48) + (u32)(2) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) * (f32)(scale))); });
        ({ u32 _t8 = ((m + 292 /*.CENTERFORCE*/) + (u32)(0) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))))); });
        ({ u32 _t9 = ((m + 292 /*.CENTERFORCE*/) + (u32)(1) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))))); });
        ({ u32 _t10 = ((m + 292 /*.CENTERFORCE*/) + (u32)(2) * 4u); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))))); });
        (flag = (s32)(((((s32)(pp_ld_s8((m + 1996 /*.unk7CC*/)))) == 2))));
        if ((((((s32)(pp_ld_s8(0x8017A634u))) == 1) || (((((s32)(pp_ld_s8(0x8017A634u))) == 2) && flag))) || (pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 48)))) > (pp_ld_f32((m + 1596 /*.unk63C*/)) * 0x1.99999a0000000p-1f))))
            {
                if ((((pp_ld_s32(0x8014A110u) != 6) && (((s32)(pp_ld_s8((m + 1600 /*.unk640*/)))) == 0)) && (((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((m + 1990 /*.net_node*/))) * 952u) + 857 /*.unk359*/)))) != 2)))
                    {
                        pp_st_s8((m + 1600 /*.unk640*/), ((s8)(1)));
                    }
            }
    }
}

PPRet pp_thunk_random_float(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_random_float((s32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_random_float = { "random_float", 0x800FD9F8u, "iiiii", 'v', 32, pp_thunk_random_float, 'g' };
