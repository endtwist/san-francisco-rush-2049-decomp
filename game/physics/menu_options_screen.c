/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : menu_options_screen
 *   ROM addr : 0x800CE358   size: 2356 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/menu_options_screen.c (byte-matched; lock src/blob/menu_options_screen.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/menu_options_screen.c (see docs/058). */
#include "pp_rt.h"

void pp_menu_options_screen(u32 m, u32 m1, u32 m2, u32 dir, u32 pos);

/* menu_options_screen @ 0x800CE358: mechanically ported by port.py */
void pp_menu_options_screen(u32 m, u32 m1, u32 m2, u32 dir, u32 pos)
{
    PP_FRAME(_fp, 72);
    {
        f32 mass;
        f32 scale;
        s32 beside;
        s32 behind;
        s32 flag;
        s32 k;
        s32 time;
        u32 c1;
        u32 c2;
        (c1 = (u32)((0x80152818u + (u32)(pp_ld_s16((m1 + 1990 /*Model.slot*/))) * 952u)));
        (c2 = (u32)((0x80152818u + (u32)(pp_ld_s16((m2 + 1990 /*Model.slot*/))) * 952u)));
        if ((((((s32)(pp_ld_s16((m1 + 1990 /*Model.slot*/)))) >= 0) && (((s32)(pp_ld_s16((m2 + 1990 /*Model.slot*/)))) >= 0)) && (pp_ld_s32(0x8014A110u) != 6)))
            {
                if (pp_ld_s8((c1 + 863 /*Car.unk35F*/)))
                    {
                        pp_st_s8((m2 + 1600 /*Model.unk640*/), ((s8)(1)));
                        pp_st_s8((c1 + 863 /*Car.unk35F*/), ((s8)(0)));
                        ({ u32 _t1 = ((m2 + 544 /*Model.unk220*/) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(0x1.0000000000000p-1f))); });
                        ({ u32 _t2 = ((m2 + 544 /*Model.unk220*/) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(0x1.0000000000000p-1f))); });
                        ({ u32 _t3 = ((m2 + 544 /*Model.unk220*/) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(0x1.0000000000000p-1f))); });
                    }
                if (pp_ld_s8((c2 + 863 /*Car.unk35F*/)))
                    {
                        pp_st_s8((m1 + 1600 /*Model.unk640*/), ((s8)(1)));
                        pp_st_s8((c2 + 863 /*Car.unk35F*/), ((s8)(0)));
                        ({ u32 _t4 = ((m1 + 544 /*Model.unk220*/) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)(0x1.0000000000000p-1f))); });
                        ({ u32 _t5 = ((m1 + 544 /*Model.unk220*/) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)(0x1.0000000000000p-1f))); });
                        ({ u32 _t6 = ((m1 + 544 /*Model.unk220*/) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) * (f32)(0x1.0000000000000p-1f))); });
                    }
            }
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(0) * 4u)) - pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(1) * 4u)) - pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(2) * 4u)) - pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((m2 + 1952 /*Model.UV*/) + (u32)(0) * 12u))));
        (beside = (s32)((((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) < pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(0) * 12u) + (u32)(2) * 4u)))) && ((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) > pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(3) * 12u) + (u32)(2) * 4u)))))));
        (behind = (s32)((((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) < pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(0) * 12u) + (u32)(0) * 4u)))) && ((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) > pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(3) * 12u) + (u32)(0) * 4u)))))));
        if (((pp_ld_s32(0x8014A110u) == 6) && (((s32)(pp_ld_s8((0x8012E67Cu + (u32)(pp_ld_s8((c1 + 859 /*Car.unk35B*/))) * 1u)))) != ((s32)(pp_ld_s8((0x8012E67Cu + (u32)(pp_ld_s8((c2 + 859 /*Car.unk35B*/))) * 1u)))))))
            {
                if (((((((s32)(pp_ld_s8((c1 + 900 /*Car.unk384*/)))) == 5) && (((s32)(pp_ld_s16((m2 + 1732 /*Model.unk6C4*/)))) == (-1))) && (pp_ld_f32((c1 + 940 /*Car.unk3AC*/)) <= ((f32)(0)))) && (((s32)(pp_ld_s8((c2 + 856 /*Car.unk358*/)))) == 0)))
                    {
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(0) * 4u)) - pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(1) * 4u)) - pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(1) * 4u))));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m2 + 1940 /*Model.RWR*/) + (u32)(2) * 4u)) - pp_ld_f32(((m1 + 1940 /*Model.RWR*/) + (u32)(2) * 4u))));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 60))), pp_ai((u32)(((m1 + 1952 /*Model.UV*/) + (u32)(0) * 12u))));
                        if ((pp_ld_f32(((_fp + 60) + (u32)(2) * 4u)) > 0x1.2000000000000p+1f))
                            {
                                pp_st_f32((c1 + 940 /*Car.unk3AC*/), 0x1.5555540000000p-2f);
                                ({ u32 _t7 = (c1 + 901 /*Car.unk385*/); s8 _o = pp_ld_s8(_t7); s8 _n = (s8)(_o - 1); pp_st_s8(_t7, _n); _o; });
                                (time = (s32)(160));
                                (time = (s32)((f32)time + (f32)((pp_ld_f32((m1 + 1008 /*Model.unk3F0*/)) * 0x1.c000000000000p+2f))));
                                pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai((u32)(c1)), pp_ai((u32)(c2)), pp_ai((u32)(time)));
                            }
                    }
                else
                    if (((((((s32)(pp_ld_s8((c2 + 900 /*Car.unk384*/)))) == 5) && (((s32)(pp_ld_s16((m1 + 1732 /*Model.unk6C4*/)))) == (-1))) && (pp_ld_f32((c2 + 940 /*Car.unk3AC*/)) <= ((f32)(0)))) && (((s32)(pp_ld_s8((c1 + 856 /*Car.unk358*/)))) == 0)))
                        {
                            if ((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) > 0x1.2000000000000p+1f))
                                {
                                    pp_st_f32((c2 + 940 /*Car.unk3AC*/), 0x1.5555540000000p-2f);
                                    ({ u32 _t8 = (c2 + 901 /*Car.unk385*/); s8 _o = pp_ld_s8(_t8); s8 _n = (s8)(_o - 1); pp_st_s8(_t8, _n); _o; });
                                    (time = (s32)(160));
                                    (time = (s32)((f32)time + (f32)((pp_ld_f32((m2 + 1008 /*Model.unk3F0*/)) * 0x1.c000000000000p+2f))));
                                    pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai((u32)(c2)), pp_ai((u32)(c1)), pp_ai((u32)(time)));
                                }
                        }
            }
        if ((beside && behind))
            {
                pp_call_v(0x800CE1ECu, "iiii", "menu_load_options", 4, pp_ai((u32)(m)), pp_ai((u32)(m1)), pp_ai((u32)(m2)), pp_ai((u32)(dir)));
                return;
            }
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((m1 + 1928 /*Model.RWV*/) + (u32)(0) * 4u)) - pp_ld_f32(((m2 + 1928 /*Model.RWV*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((m1 + 1928 /*Model.RWV*/) + (u32)(1) * 4u)) - pp_ld_f32(((m2 + 1928 /*Model.RWV*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((m1 + 1928 /*Model.RWV*/) + (u32)(2) * 4u)) - pp_ld_f32(((m2 + 1928 /*Model.RWV*/) + (u32)(2) * 4u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 36))), pp_ai((u32)(((m2 + 1952 /*Model.UV*/) + (u32)(0) * 12u))));
        if (beside)
            {
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((f32)(0)));
            }
        else
            {
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(2) * 4u)) * 0x1.f400000000000p+10f));
                if ((pp_ld_f32((pos + (u32)(2) * 4u)) > 0x0.0p+0f))
                    {
                        if ((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) > (-0x1.f400000000000p+11f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (-0x1.f400000000000p+11f));
                            }
                    }
                else
                    if ((pp_ld_f32((pos + (u32)(2) * 4u)) < 0x0.0p+0f))
                        {
                            if ((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) < 0x1.f400000000000p+11f))
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x1.f400000000000p+11f);
                                }
                        }
            }
        if (behind)
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((f32)(0)));
            }
        else
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(0) * 4u)) * 0x1.f400000000000p+10f));
                if ((pp_ld_f32((pos + (u32)(0) * 4u)) > 0x0.0p+0f))
                    {
                        if ((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) > (-0x1.f400000000000p+11f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (-0x1.f400000000000p+11f));
                            }
                        if (beside)
                            {
                                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) - pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(2) * 12u) + (u32)(0) * 4u))));
                                (k = (s32)(20000));
                                ({ u32 _t9 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) * (f32)((((f32)(k)) * fabsf(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))))); });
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
                            if (beside)
                                {
                                    pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) - pp_ld_f32((((m2 + 244 /*Model.BODYR*/) + (u32)(1) * 12u) + (u32)(0) * 4u))));
                                    (k = (s32)(20000));
                                    ({ u32 _t10 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) * (f32)((((f32)(k)) * fabsf(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))))); });
                                    if ((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) > pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))))
                                        {
                                            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)));
                                        }
                                }
                        }
            }
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 36) + (u32)(1) * 4u)) * 0x1.9000000000000p+6f));
        (mass = (f32)((((pp_ld_f32((m1 + 1476 /*Model.mass*/)) + pp_ld_f32((m2 + 1476 /*Model.mass*/)))) * 0x1.0000000000000p-1f)));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((m2 + 1952 /*Model.UV*/) + (u32)(0) * 12u))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 48))), pp_ai((u32)(((m1 + 1952 /*Model.UV*/) + (u32)(0) * 12u))));
        (scale = (f32)((pp_ld_f32((m2 + 1476 /*Model.mass*/)) / mass)));
        ({ u32 _t11 = ((_fp + 48) + (u32)(0) * 4u); pp_st_f32(_t11, (f32)((f32)pp_ld_f32(_t11) * (f32)(scale))); });
        ({ u32 _t12 = ((_fp + 48) + (u32)(1) * 4u); pp_st_f32(_t12, (f32)((f32)pp_ld_f32(_t12) * (f32)(scale))); });
        ({ u32 _t13 = ((_fp + 48) + (u32)(2) * 4u); pp_st_f32(_t13, (f32)((f32)pp_ld_f32(_t13) * (f32)(scale))); });
        ({ u32 _t14 = ((m1 + 292 /*Model.CENTERFORCE*/) + (u32)(0) * 4u); pp_st_f32(_t14, (f32)((f32)pp_ld_f32(_t14) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))))); });
        ({ u32 _t15 = ((m1 + 292 /*Model.CENTERFORCE*/) + (u32)(1) * 4u); pp_st_f32(_t15, (f32)((f32)pp_ld_f32(_t15) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))))); });
        ({ u32 _t16 = ((m1 + 292 /*Model.CENTERFORCE*/) + (u32)(2) * 4u); pp_st_f32(_t16, (f32)((f32)pp_ld_f32(_t16) - (f32)(pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))))); });
        (flag = (s32)((((((s32)(pp_ld_s8((m1 + 1996 /*Model.unk7CC*/)))) == 2)) || ((((s32)(pp_ld_s8((m2 + 1996 /*Model.unk7CC*/)))) == 2)))));
        if ((((((s32)(pp_ld_s8(0x8017A634u))) == 1) || (((((s32)(pp_ld_s8(0x8017A634u))) == 2) && flag))) || (pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 48)))) > (pp_ld_f32((m1 + 1596 /*Model.unk63C*/)) * 0x1.0000000000000p-1f))))
            {
                if ((((pp_ld_s32(0x8014A110u) != 6) && (((s32)(pp_ld_s8((m1 + 1600 /*Model.unk640*/)))) == 0)) && (((s32)(pp_ld_s8((c1 + 857 /*Car.unk359*/)))) != 2)))
                    {
                        pp_st_s8((m1 + 1600 /*Model.unk640*/), ((s8)(1)));
                    }
            }
        (scale = (f32)((pp_ld_f32((m1 + 1476 /*Model.mass*/)) / mass)));
        ({ u32 _t17 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t17, (f32)((f32)pp_ld_f32(_t17) * (f32)(scale))); });
        ({ u32 _t18 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t18, (f32)((f32)pp_ld_f32(_t18) * (f32)(scale))); });
        ({ u32 _t19 = ((_fp + 0) + (u32)(2) * 4u); pp_st_f32(_t19, (f32)((f32)pp_ld_f32(_t19) * (f32)(scale))); });
        pp_st_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(0) * 4u), (pp_ld_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))));
        pp_st_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(1) * 4u), (pp_ld_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))));
        pp_st_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(2) * 4u), (pp_ld_f32(((m2 + 292 /*Model.CENTERFORCE*/) + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
        if ((((((s32)(pp_ld_s8(0x8017A634u))) == 1) || (((((s32)(pp_ld_s8(0x8017A634u))) == 2) && flag))) || (pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((_fp + 0)))) > (pp_ld_f32((m2 + 1596 /*Model.unk63C*/)) * 0x1.0000000000000p-1f))))
            {
                if ((((pp_ld_s32(0x8014A110u) != 6) && (((s32)(pp_ld_s8((m2 + 1600 /*Model.unk640*/)))) == 0)) && (((s32)(pp_ld_s8((c2 + 857 /*Car.unk359*/)))) != 2)))
                    {
                        pp_st_s8((m2 + 1600 /*Model.unk640*/), ((s8)(1)));
                    }
            }
    }
}

PPRet pp_thunk_menu_options_screen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_options_screen((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_menu_options_screen = { "menu_options_screen", 0x800CE358u, "iiiii", 'v', 32, pp_thunk_menu_options_screen, 'g' };
