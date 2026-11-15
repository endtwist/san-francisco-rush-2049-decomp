/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C2430
 *   ROM addr : 0x800C2430   size: 660 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_scene_manager/group.c (byte-matched; lock src/blob/groups/frontier_camera_scene_manager/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C2430.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800C1B60(s32 idx, s32 code, s32 hits);
void pp_func_800C2430(s32 idx);

/* NOTE: func_800C2430: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2430: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C1B60.i: ROM stack slot 24(sp) of the 32-byte frame (data/romslots.txt, verified in retail code) */

static /* func_800C1B60 @ 0x800C1B60: mechanically ported by port.py */
void pp_func_800C1B60(s32 idx, s32 code, s32 hits)
{
    PP_FRAME(_fp, 32);
    u32 _fp_rom = _fp + 0;   /* the ROM's 32-byte frame (data/romslots.txt) */
    {
        u32 p;
        (p = (u32)((0x80152038u + (u32)(idx) * 120u)));
        pp_st_s32((p + 116 /*Stunt.flag*/), 0);
        pp_st_s16((p + 0 /*Stunt.active*/), ((s16)(1)));
        pp_st_f32((p + 4 /*Stunt.time*/), pp_ld_f32(0x801543CCu));
        if ((code != 11))
            {
                if (((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(code) * 2u)))) == 0) && (pp_ld_s32((p + 24 /*Stunt.count*/)) > 0)))
                    {
                        ({ u32 _t1 = (p + 104 /*Stunt.mult*/); s32 _o = pp_ld_s32(_t1); s32 _n = (s32)(_o + 1); pp_st_s32(_t1, _n); _o; });
                        ({ u32 _t2 = (p + 112 /*Stunt.s70*/); s32 _o = pp_ld_s32(_t2); s32 _n = (s32)(_o + 1); pp_st_s32(_t2, _n); _o; });
                    }
                ({ u32 _t3 = ((p + 32 /*Stunt.cnt*/) + (u32)(code) * 2u); s16 _o = pp_ld_s16(_t3); s16 _n = (s16)(_o + 1); pp_st_s16(_t3, _n); _o; });
            }
        if ((code != pp_ld_s32((p + 28 /*Stunt.lastcode*/))))
            {
                pp_st_s32((p + 28 /*Stunt.lastcode*/), code);
                ({ u32 _t4 = (p + 24 /*Stunt.count*/); s32 _o = pp_ld_s32(_t4); s32 _n = (s32)(_o + 1); pp_st_s32(_t4, _n); _o; });
            }
        switch (code)
            {
                case 0:
                    case 1:
                        case 2:
                            case 3:
                                case 4:
                                    case 7:
                                        case 8:
                                            pp_st_s32((_fp_rom + 24), 5);
                break;
                case 5:
                    case 6:
                        pp_st_s32((_fp_rom + 24), 3);
                break;
                case 9:
                    pp_st_s32((_fp_rom + 24), 5);
                break;
                case 11:
                    pp_st_s32((p + 116 /*Stunt.flag*/), 1);
                pp_st_s32((_fp_rom + 24), 0);
                break;
            }
        ({ u32 _t5 = (p + 12 /*Stunt.cur*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) + (s32)(pp_ld_s32((_fp_rom + 24))))); });
        pp_st_s32((p + 108 /*Stunt.prev*/), pp_ld_s32((p + 104 /*Stunt.mult*/)));
        if ((code == 11))
            {
                (hits = (s32)(0));
                if ((((s32)(pp_ld_s16((p + 2 /*Stunt.done*/)))) == 0))
                    {
                        for (pp_st_s32((_fp_rom + 24), 0); (pp_ld_s32((_fp_rom + 24)) < 10); ({ u32 _t6 = (_fp_rom + 24); s32 _o = pp_ld_s32(_t6); s32 _n = (s32)(_o + 1); pp_st_s32(_t6, _n); _o; }))
                            {
                                if ((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u)))) > 0))
                                    {
                                        (hits++);
                                    }
                                ({ u32 _t7 = ((p + 72 /*Stunt.hist*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u); pp_st_s16(_t7, (s16)((s32)pp_ld_s16(_t7) + (s32)(((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u))))))); });
                            }
                        if (((((((((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(0) * 2u)))) != 0) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(1) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(2) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(3) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(4) * 2u)))) != 0))) && (pp_ld_f32((p + 96 /*Stunt.f60*/)) <= 0x1.0000000000000p+0f)) && (((hits == 1) || (((hits == 2) && (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(9) * 2u)))) != 0)))))))
                            {
                                if ((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(4) * 2u)))) != 0))
                                    {
                                        pp_st_s8((p + 102 /*Stunt.s66*/), ((s8)(11)));
                                        ({ u32 _t8 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t8, (s32)((s32)pp_ld_s32(_t8) + (s32)(15))); });
                                    }
                                else
                                    if (((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(0) * 2u)))) != 0) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(1) * 2u)))) != 0)))
                                        {
                                            ({ u32 _t9 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t9, (s32)((s32)pp_ld_s32(_t9) + (s32)(25))); });
                                            pp_st_s8((p + 102 /*Stunt.s66*/), ((s8)(13)));
                                        }
                                    else
                                        {
                                            ({ u32 _t10 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t10, (s32)((s32)pp_ld_s32(_t10) + (s32)(25))); });
                                            pp_st_s8((p + 102 /*Stunt.s66*/), ((s8)(12)));
                                        }
                            }
                        else
                            if ((((((((((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(9) * 2u)))) != 0) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(5) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(0) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(1) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(2) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(3) * 2u)))) != 0)) || (((s32)(pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(4) * 2u)))) != 0)))
                                {
                                    if ((pp_ld_f32((p + 96 /*Stunt.f60*/)) == 0x0.0p+0f))
                                        {
                                            ({ u32 _t11 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t11, (s32)((s32)pp_ld_s32(_t11) + (s32)(7))); });
                                            pp_st_s8((p + 100 /*Stunt.s64*/), ((s8)(1)));
                                        }
                                    else
                                        if ((pp_ld_f32((p + 96 /*Stunt.f60*/)) <= 0x1.8000000000000p+1f))
                                            {
                                                ({ u32 _t12 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t12, (s32)((s32)pp_ld_s32(_t12) + (s32)(2))); });
                                                pp_st_s8((p + 100 /*Stunt.s64*/), ((s8)(2)));
                                            }
                                }
                        if ((hits >= 3))
                            {
                                pp_st_s8((p + 102 /*Stunt.s66*/), ((s8)(hits)));
                                switch (hits)
                                    {
                                        case 3:
                                            ({ u32 _t13 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t13, (s32)((s32)pp_ld_s32(_t13) + (s32)(10))); });
                                        break;
                                        case 4:
                                            ({ u32 _t14 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t14, (s32)((s32)pp_ld_s32(_t14) + (s32)(20))); });
                                        break;
                                        case 5:
                                            ({ u32 _t15 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t15, (s32)((s32)pp_ld_s32(_t15) + (s32)(40))); });
                                        break;
                                        case 6:
                                            ({ u32 _t16 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t16, (s32)((s32)pp_ld_s32(_t16) + (s32)(60))); });
                                        break;
                                        case 7:
                                            ({ u32 _t17 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t17, (s32)((s32)pp_ld_s32(_t17) + (s32)(80))); });
                                        break;
                                        case 8:
                                            ({ u32 _t18 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t18, (s32)((s32)pp_ld_s32(_t18) + (s32)(100))); });
                                        break;
                                        case 9:
                                            ({ u32 _t19 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t19, (s32)((s32)pp_ld_s32(_t19) + (s32)(500))); });
                                        break;
                                        case 10:
                                            ({ u32 _t20 = (p + 104 /*Stunt.mult*/); pp_st_s32(_t20, (s32)((s32)pp_ld_s32(_t20) + (s32)(1000))); });
                                        break;
                                    }
                            }
                        if ((pp_ld_s32((p + 104 /*Stunt.mult*/)) >= 2))
                            {
                                pp_st_s32((p + 12 /*Stunt.cur*/), (pp_ld_s32((p + 12 /*Stunt.cur*/)) * pp_ld_s32((p + 104 /*Stunt.mult*/))));
                            }
                        ({ u32 _t21 = (p + 20 /*Stunt.total*/); pp_st_s32(_t21, (s32)((s32)pp_ld_s32(_t21) + (s32)(pp_ld_s32((p + 12 /*Stunt.cur*/))))); });
                        if ((pp_ld_s32((p + 8 /*Stunt.best*/)) < pp_ld_s32((p + 12 /*Stunt.cur*/))))
                            {
                                pp_st_s32((p + 8 /*Stunt.best*/), pp_ld_s32((p + 12 /*Stunt.cur*/)));
                            }
                    }
                pp_st_s8((p + 103 /*Stunt.s67*/), pp_ld_s8((p + 102 /*Stunt.s66*/)));
                pp_st_s32((p + 16 /*Stunt.last*/), pp_ld_s32((p + 12 /*Stunt.cur*/)));
                pp_st_s8((p + 101 /*Stunt.s65*/), pp_ld_s8((p + 100 /*Stunt.s64*/)));
                for (pp_st_s32((_fp_rom + 24), 0); (pp_ld_s32((_fp_rom + 24)) < 10); ({ u32 _t22 = (_fp_rom + 24); s32 _o = pp_ld_s32(_t22); s32 _n = (s32)(_o + 1); pp_st_s32(_t22, _n); _o; }))
                    {
                        pp_st_s16(((p + 52 /*Stunt.prevcnt*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u), pp_ld_s16(((p + 32 /*Stunt.cnt*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u)));
                        pp_st_s16(((p + 32 /*Stunt.cnt*/) + (u32)(pp_ld_s32((_fp_rom + 24))) * 2u), ((s16)(0)));
                    }
                pp_st_s8((p + 102 /*Stunt.s66*/), ((s8)(0)));
                pp_st_s8((p + 100 /*Stunt.s64*/), ((s8)(0)));
                pp_st_s32((p + 104 /*Stunt.mult*/), 1);
                pp_st_s32((p + 112 /*Stunt.s70*/), 0);
                pp_st_s32((p + 24 /*Stunt.count*/), 0);
                pp_st_s32((p + 12 /*Stunt.cur*/), 0);
                pp_st_f32((p + 96 /*Stunt.f60*/), 0x0.0p+0f);
                pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai((u32)(((u32)((0x801569B8u + (u32)(idx) * 124u))))), pp_ai((u32)(0)), pp_ai((u32)(((u32)(124)))));
                ({ u32 _t23 = ((0x801569B8u + (u32)(idx) * 124u) + 0 /*Ply.flags*/); pp_st_s32(_t23, (s32)((s32)pp_ld_s32(_t23) | (s32)(352321536))); });
            }
    }
}

/* func_800C2430 @ 0x800C2430: mechanically ported by port.py */
void pp_func_800C2430(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        s32 fl;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (fl = (s32)(pp_ld_s32((p + 0 /*Ply.flags*/))));
        if ((fl & 64))
            {
                if (((pp_ld_s32(0x80156BC8u) != 0) || (pp_ld_s32(0x80157238u) >= 3)))
                    {
                        pp_st_s32((p + 0 /*Ply.flags*/), (fl & (~64)));
                    }
                else
                    {
                        (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                        ({ u32 _t1 = (p + 16 /*Ply.a10*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((c + 872 /*PCar.vx*/))))); });
                        ({ u32 _t2 = (p + 20 /*Ply.a14*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32((c + 876 /*PCar.vy*/))))); });
                        ({ u32 _t3 = (p + 24 /*Ply.a18*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((c + 880 /*PCar.vz*/))))); });
                    }
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), fabsf(pp_ld_f32((p + 16 /*Ply.a10*/))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), fabsf(pp_ld_f32((p + 20 /*Ply.a14*/))));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), fabsf(pp_ld_f32((p + 24 /*Ply.a18*/))));
                if (((pp_ld_f32(0x80123EECu) < pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))) || (pp_ld_f32(0x80123EECu) < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))))
                    {
                        ({ u32 _t4 = (p + 0 /*Ply.flags*/); pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) & (s32)((~64)))); });
                        return;
                    }
                if (((((pp_ld_f32(0x80123EF0u) < pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) && (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) < pp_ld_f32(0x80123EF4u)))) || ((((((pp_ld_s32(0x80156BC8u) != 0) || (pp_ld_s32(0x80157238u) > 0)) || ((pp_ld_s32((((c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))))) + 232 /*PCar.fE8*/)) & 1048576)))) && (pp_ld_f32(0x80123EF8u) < pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)))))))
                    {
                        ({ u32 _t5 = (p + 0 /*Ply.flags*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) & (s32)((~128)))); });
                        if ((pp_ld_f32((p + 16 /*Ply.a10*/)) > 0x0.0p+0f))
                            {
                                pp_func_800C1B60(idx, 0, 0);
                                ({ u32 _t6 = (p + 16 /*Ply.a10*/); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32(0x80123EFCu)))); });
                            }
                        else
                            {
                                pp_func_800C1B60(idx, 1, 0);
                                ({ u32 _t7 = (p + 16 /*Ply.a10*/); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) + (f32)(pp_ld_f32(0x80123F00u)))); });
                            }
                        pp_st_f32((p + 24 /*Ply.a18*/), 0x0.0p+0f);
                        pp_st_f32((p + 20 /*Ply.a14*/), 0x0.0p+0f);
                    }
            }
        else
            if ((((pp_ld_s32(0x80161360u) != 0) && (pp_ld_f32((0x80161388u + (u32)(1) * 4u)) < pp_ld_f32((0x80161388u + (u32)(0) * 4u)))) && (pp_ld_f32((0x80161388u + (u32)(2) * 4u)) < pp_ld_f32((0x80161388u + (u32)(0) * 4u)))))
                {
                    pp_st_s32((p + 0 /*Ply.flags*/), (fl | 64));
                    (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                    pp_st_f32((p + 16 /*Ply.a10*/), pp_ld_f32((c + 872 /*PCar.vx*/)));
                    pp_st_f32((p + 20 /*Ply.a14*/), pp_ld_f32((c + 876 /*PCar.vy*/)));
                    pp_st_f32((p + 24 /*Ply.a18*/), pp_ld_f32((c + 880 /*PCar.vz*/)));
                }
    }
}

PPRet pp_thunk_func_800C2430(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C2430((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C2430 = { "func_800C2430", 0x800C2430u, "i", 'v', 32, pp_thunk_func_800C2430, 'g' };
