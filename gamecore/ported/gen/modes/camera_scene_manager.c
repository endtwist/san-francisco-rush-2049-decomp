/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_scene_manager
 *   ROM addr : 0x800C2BE0   size: 2456 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_camera_scene_manager/group.c (byte-matched; lock src/blob/groups/frontier_camera_scene_manager/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_scene_manager.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800C1B60(s32 idx, s32 code, s32 hits);
static void pp_func_800C2430(s32 idx);
static void pp_func_800C26C4(s32 idx);
static void pp_func_800C2944(s32 idx);
static void pp_func_800C2004(s32 idx);
static void pp_func_800C220C(s32 idx);
static void pp_func_800C2418(s32 idx);
static void pp_func_800C2420(s32 idx);
static void pp_func_800C2428(s32 idx);
void pp_camera_scene_manager(void);

/* NOTE: camera_scene_manager: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2428: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2420: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2418: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C220C: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2004: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2944: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C2944: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

/* NOTE: func_800C26C4: call to func_800C1B60 with 2 of 3 args, missing args passed as 0 */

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

static /* func_800C2430 @ 0x800C2430: mechanically ported by port.py */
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

static /* func_800C26C4 @ 0x800C26C4: mechanically ported by port.py */
void pp_func_800C26C4(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        f32 d;
        s32 fl;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (fl = (s32)(pp_ld_s32((p + 0 /*Ply.flags*/))));
        if ((fl & 16))
            {
                if (((pp_ld_s32(0x80156BD8u) != 0) || (pp_ld_s32(0x80157238u) >= 3)))
                    {
                        pp_st_s32((p + 0 /*Ply.flags*/), (fl & (~16)));
                    }
                else
                    {
                        (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                        ({ u32 _t1 = (p + 28 /*Ply.a1C*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((c + 872 /*PCar.vx*/))))); });
                        ({ u32 _t2 = (p + 32 /*Ply.a20*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32((c + 876 /*PCar.vy*/))))); });
                        ({ u32 _t3 = (p + 36 /*Ply.a24*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((c + 880 /*PCar.vz*/))))); });
                    }
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), fabsf(pp_ld_f32((p + 28 /*Ply.a1C*/))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), fabsf(pp_ld_f32((p + 32 /*Ply.a20*/))));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), fabsf(pp_ld_f32((p + 36 /*Ply.a24*/))));
                if (((pp_ld_f32(0x80123F04u) < pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) || (pp_ld_f32(0x80123F04u) < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))))
                    {
                        ({ u32 _t4 = (p + 0 /*Ply.flags*/); pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) & (s32)((~16)))); });
                        return;
                    }
                if (((((pp_ld_f32(0x80123F08u) < pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))) && (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) < pp_ld_f32(0x80123F0Cu)))) || ((((((pp_ld_s32(0x80156BD8u) != 0) || (pp_ld_s32(0x80157238u) > 0)) || ((pp_ld_s32((((c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))))) + 232 /*PCar.fE8*/)) & 1048576)))) && (pp_ld_f32(0x80123F10u) < pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)))))))
                    {
                        ({ u32 _t5 = (p + 0 /*Ply.flags*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) & (s32)((~128)))); });
                        pp_func_800C1B60(idx, 4, 0);
                        (d = (f32)((((pp_ld_f32((p + 32 /*Ply.a20*/)) > 0x0.0p+0f)) ? pp_ld_f32(0x80123F14u) : pp_ld_f32(0x80123F18u))));
                        pp_st_f32((p + 36 /*Ply.a24*/), 0x0.0p+0f);
                        pp_st_f32((p + 28 /*Ply.a1C*/), 0x0.0p+0f);
                        pp_st_f32((p + 32 /*Ply.a20*/), (pp_ld_f32((p + 32 /*Ply.a20*/)) + d));
                    }
            }
        else
            if ((((pp_ld_s32(0x80161360u) != 0) && (pp_ld_f32((0x80161388u + (u32)(0) * 4u)) < pp_ld_f32((0x80161388u + (u32)(1) * 4u)))) && (pp_ld_f32((0x80161388u + (u32)(2) * 4u)) < pp_ld_f32((0x80161388u + (u32)(1) * 4u)))))
                {
                    pp_st_s32((p + 0 /*Ply.flags*/), (fl | 16));
                    (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                    pp_st_f32((p + 28 /*Ply.a1C*/), pp_ld_f32((c + 872 /*PCar.vx*/)));
                    pp_st_f32((p + 32 /*Ply.a20*/), pp_ld_f32((c + 876 /*PCar.vy*/)));
                    pp_st_f32((p + 36 /*Ply.a24*/), pp_ld_f32((c + 880 /*PCar.vz*/)));
                }
    }
}

static /* func_800C2944 @ 0x800C2944: mechanically ported by port.py */
void pp_func_800C2944(s32 idx)
{
    PP_FRAME(_fp, 16);
    {
        u32 p;
        u32 c;
        s32 fl;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (fl = (s32)(pp_ld_s32((p + 0 /*Ply.flags*/))));
        if ((fl & 32))
            {
                if (((pp_ld_s32(0x80156CE4u) != 0) || (pp_ld_s32(0x80157238u) >= 3)))
                    {
                        pp_st_s32((p + 0 /*Ply.flags*/), (fl & (~32)));
                    }
                else
                    {
                        (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                        ({ u32 _t1 = (p + 4 /*Ply.a04*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((c + 872 /*PCar.vx*/))))); });
                        ({ u32 _t2 = (p + 8 /*Ply.a08*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32((c + 876 /*PCar.vy*/))))); });
                        ({ u32 _t3 = (p + 12 /*Ply.a0C*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32((c + 880 /*PCar.vz*/))))); });
                    }
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), fabsf(pp_ld_f32((p + 4 /*Ply.a04*/))));
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), fabsf(pp_ld_f32((p + 8 /*Ply.a08*/))));
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), fabsf(pp_ld_f32((p + 12 /*Ply.a0C*/))));
                if (((pp_ld_f32(0x80123F1Cu) < pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) || (pp_ld_f32(0x80123F20u) < pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)))))
                    {
                        ({ u32 _t4 = (p + 0 /*Ply.flags*/); pp_st_s32(_t4, (s32)((s32)pp_ld_s32(_t4) & (s32)((~32)))); });
                        return;
                    }
                if (((((pp_ld_f32(0x80123F24u) < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))) && (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) < pp_ld_f32(0x80123F28u)))) || ((((((pp_ld_s32(0x80156CE4u) != 0) || (pp_ld_s32(0x80157238u) > 0)) || ((pp_ld_s32(((0x80152818u + (u32)(idx) * 952u) + 232 /*PCar.fE8*/)) & 1048576)))) && (pp_ld_f32(0x80123F2Cu) < pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)))))))
                    {
                        ({ u32 _t5 = (p + 0 /*Ply.flags*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) & (s32)((~128)))); });
                        if ((pp_ld_f32((p + 12 /*Ply.a0C*/)) > 0x0.0p+0f))
                            {
                                pp_func_800C1B60(idx, 3, 0);
                                ({ u32 _t6 = (p + 12 /*Ply.a0C*/); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32(0x80123F30u)))); });
                            }
                        else
                            {
                                pp_func_800C1B60(idx, 2, 0);
                                ({ u32 _t7 = (p + 12 /*Ply.a0C*/); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) + (f32)(pp_ld_f32(0x80123F34u)))); });
                            }
                        pp_st_f32((p + 8 /*Ply.a08*/), 0x0.0p+0f);
                        pp_st_f32((p + 4 /*Ply.a04*/), 0x0.0p+0f);
                    }
            }
        else
            if ((((pp_ld_s32(0x80161360u) != 0) && (pp_ld_f32((0x80161388u + (u32)(1) * 4u)) < pp_ld_f32((0x80161388u + (u32)(2) * 4u)))) && (pp_ld_f32((0x80161388u + (u32)(0) * 4u)) < pp_ld_f32((0x80161388u + (u32)(2) * 4u)))))
                {
                    pp_st_s32((p + 0 /*Ply.flags*/), (fl | 32));
                    (c = (u32)(((u32)(((u32)((0x80152818u + (u32)(idx) * 952u)))))));
                    pp_st_f32((p + 4 /*Ply.a04*/), pp_ld_f32((c + 872 /*PCar.vx*/)));
                    pp_st_f32((p + 8 /*Ply.a08*/), pp_ld_f32((c + 876 /*PCar.vy*/)));
                    pp_st_f32((p + 12 /*Ply.a0C*/), pp_ld_f32((c + 880 /*PCar.vz*/)));
                }
    }
}

static /* func_800C2004 @ 0x800C2004: mechanically ported by port.py */
void pp_func_800C2004(s32 idx)
{
    {
        u32 p;
        u32 h;
        s32 fl;
        f32 r;
        f32 dt;
        f32 zero;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (h = (u32)(((((u32)(0x8014A250u))) + (u32)(idx) * 2056u)));
        (fl = (s32)(pp_ld_s32((p + 0 /*Ply.flags*/))));
        if ((fl & 4))
            {
                if (((((((pp_ld_s32(0x80157238u) >= 3) || (pp_ld_s32(0x8015F730u) > 0)) || (pp_ld_f32((h + 1524 /*HudRec.f5F4*/)) > 0x1.8000000000000p-1f)) || (pp_ld_f32((h + 1528 /*HudRec.f5F8*/)) > 0x1.8000000000000p-1f)) || (pp_ld_f32((h + 1516 /*HudRec.f5EC*/)) < 0x1.0000000000000p+0f)) || (pp_ld_f32((h + 1520 /*HudRec.f5F0*/)) < 0x1.0000000000000p+0f)))
                    {
                        pp_st_s32((p + 0 /*Ply.flags*/), (fl & (~4)));
                        pp_st_f32((p + 80 /*Ply.t50*/), pp_ld_f32(0x801543CCu));
                        (r = (f32)((pp_ld_f32((p + 80 /*Ply.t50*/)) - pp_ld_f32((p + 76 /*Ply.t4C*/)))));
                        if ((r > 0x1.0000000000000p-2f))
                            {
                                (r = (f32)((f32)r - (f32)(0x1.0000000000000p-2f)));
                                while ((r > 0x0.0p+0f))
                                    {
                                        pp_func_800C1B60(idx, 7, 0);
                                        (r = (f32)((f32)r - (f32)(0x1.3333340000000p-3f)));
                                    }
                            }
                    }
            }
        else
            if (((((pp_ld_s32(0x80157238u) == 2) && (pp_ld_s32(0x8015F728u) == 2))) || ((((((pp_ld_f32((h + 1524 /*HudRec.f5F4*/)) < 0x1.8000000000000p-1f) || (pp_ld_f32((h + 1528 /*HudRec.f5F8*/)) < 0x1.8000000000000p-1f))) && (pp_ld_f32((h + 1516 /*HudRec.f5EC*/)) > 0x1.4000000000000p+1f)) && (pp_ld_f32((h + 1520 /*HudRec.f5F0*/)) > 0x1.4000000000000p+1f)))))
                {
                    pp_st_s32((p + 0 /*Ply.flags*/), (fl | 4));
                    pp_st_f32((p + 76 /*Ply.t4C*/), pp_ld_f32(0x801543CCu));
                    pp_st_f32((p + 80 /*Ply.t50*/), (-0x1.0000000000000p+0f));
                }
    }
}

static /* func_800C220C @ 0x800C220C: mechanically ported by port.py */
void pp_func_800C220C(s32 idx)
{
    {
        u32 p;
        u32 h;
        s32 fl;
        f32 r;
        f32 dt;
        f32 zero;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (h = (u32)(((((u32)(0x8014A250u))) + (u32)(idx) * 2056u)));
        (fl = (s32)(pp_ld_s32((p + 0 /*Ply.flags*/))));
        if ((fl & 2))
            {
                if (((((((pp_ld_s32(0x80157238u) >= 3) || (pp_ld_s32(0x8015F728u) > 0)) || (pp_ld_f32((h + 1516 /*HudRec.f5EC*/)) > 0x1.8000000000000p-1f)) || (pp_ld_f32((h + 1520 /*HudRec.f5F0*/)) > 0x1.8000000000000p-1f)) || (pp_ld_f32((h + 1524 /*HudRec.f5F4*/)) < 0x1.0000000000000p+0f)) || (pp_ld_f32((h + 1528 /*HudRec.f5F8*/)) < 0x1.0000000000000p+0f)))
                    {
                        pp_st_s32((p + 0 /*Ply.flags*/), (fl & (~2)));
                        pp_st_f32((p + 72 /*Ply.t48*/), pp_ld_f32(0x801543CCu));
                        (r = (f32)((pp_ld_f32((p + 72 /*Ply.t48*/)) - pp_ld_f32((p + 68 /*Ply.t44*/)))));
                        if ((r > 0x1.0000000000000p-2f))
                            {
                                (r = (f32)((f32)r - (f32)(0x1.0000000000000p-2f)));
                                while ((r > 0x0.0p+0f))
                                    {
                                        pp_func_800C1B60(idx, 8, 0);
                                        (r = (f32)((f32)r - (f32)(0x1.3333340000000p-3f)));
                                    }
                            }
                    }
            }
        else
            if ((((((pp_ld_s32(0x80157238u) == 2) && (pp_ld_s32(0x8015F730u) == 2))) || (((((pp_ld_f32((h + 1516 /*HudRec.f5EC*/)) < 0x1.8000000000000p-1f) || (pp_ld_f32((h + 1520 /*HudRec.f5F0*/)) < 0x1.8000000000000p-1f))) && (pp_ld_f32((h + 1524 /*HudRec.f5F4*/)) > 0x1.4000000000000p+1f)))) || (pp_ld_f32((h + 1528 /*HudRec.f5F8*/)) > 0x1.4000000000000p+1f)))
                {
                    pp_st_s32((p + 0 /*Ply.flags*/), (fl | 2));
                    pp_st_f32((p + 68 /*Ply.t44*/), pp_ld_f32(0x801543CCu));
                    pp_st_f32((p + 72 /*Ply.t48*/), (-0x1.0000000000000p+0f));
                }
    }
}

static /* func_800C2418 @ 0x800C2418: mechanically ported by port.py */
void pp_func_800C2418(s32 idx)
{
    {
        u32 p;
        f32 r;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        if ((pp_ld_s32((p + 0 /*Ply.flags*/)) & 1))
            {
                if (((pp_ld_s32(0x80157238u) >= 3) || (pp_ld_s32(0x80157238u) < 2)))
                    {
                        pp_st_f32((p + 64 /*Ply.t40*/), pp_ld_f32(0x801543CCu));
                        (r = (f32)((pp_ld_f32((p + 64 /*Ply.t40*/)) - pp_ld_f32((p + 60 /*Ply.t3C*/)))));
                        ({ u32 _t1 = (p + 0 /*Ply.flags*/); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) & (s32)((~1)))); });
                        if ((r > 0x1.0000000000000p-2f))
                            {
                                (r = (f32)((f32)r - (f32)(0x1.0000000000000p-2f)));
                                while ((r > 0x0.0p+0f))
                                    {
                                        pp_func_800C1B60(idx, 6, 0);
                                        (r = (f32)((f32)r - (f32)(0x1.3333340000000p-3f)));
                                    }
                            }
                    }
            }
        else
            if (((pp_ld_s32(0x80157238u) == 2) && (((pp_ld_s32(0x8015B248u) == 2) || (pp_ld_s32(0x8015B258u) == 2)))))
                {
                    ({ u32 _t2 = (p + 0 /*Ply.flags*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(1))); });
                    pp_st_f32((p + 64 /*Ply.t40*/), (-0x1.0000000000000p+0f));
                    pp_st_f32((p + 60 /*Ply.t3C*/), pp_ld_f32(0x801543CCu));
                }
    }
}

static /* func_800C2420 @ 0x800C2420: mechanically ported by port.py */
void pp_func_800C2420(s32 idx)
{
    {
        u32 p;
        f32 r;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        if ((pp_ld_s32((p + 0 /*Ply.flags*/)) & 256))
            {
                if (((pp_ld_s32(0x80157238u) > 0) || ((pp_ld_s32(((0x80152818u + (u32)(idx) * 952u) + 232 /*PCar.fE8*/)) & 1048576))))
                    {
                        pp_st_f32((p + 56 /*Ply.t38*/), pp_ld_f32(0x801543CCu));
                        (r = (f32)((pp_ld_f32((p + 56 /*Ply.t38*/)) - pp_ld_f32((p + 52 /*Ply.t34*/)))));
                        ({ u32 _t1 = (p + 0 /*Ply.flags*/); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) & (s32)((~256)))); });
                        while ((r > 0x1.4000000000000p+2f))
                            {
                                pp_func_800C1B60(idx, 9, 0);
                                (r = (f32)((f32)r - (f32)(0x1.0000000000000p+0f)));
                            }
                    }
            }
        else
            if ((pp_ld_s32(0x80157238u) == 0))
                {
                    ({ u32 _t2 = (p + 0 /*Ply.flags*/); pp_st_s32(_t2, (s32)((s32)pp_ld_s32(_t2) | (s32)(256))); });
                    pp_st_f32((p + 56 /*Ply.t38*/), (-0x1.0000000000000p+0f));
                    pp_st_f32((p + 52 /*Ply.t34*/), pp_ld_f32(0x801543CCu));
                }
    }
}

static /* func_800C2428 @ 0x800C2428: mechanically ported by port.py */
void pp_func_800C2428(s32 idx)
{
    {
        u32 p;
        u32 c;
        s32 n;
        f32 s;
        (p = (u32)((0x801569B8u + (u32)(idx) * 124u)));
        (c = (u32)((0x80152818u + (u32)(idx) * 952u)));
        if ((pp_ld_s32((p + 0 /*Ply.flags*/)) & 128))
            {
                (n = (s32)(0));
                if ((pp_ld_s32(0x80157238u) >= 3))
                    {
                        ({ u32 _t1 = (p + 0 /*Ply.flags*/); pp_st_s32(_t1, (s32)((s32)pp_ld_s32(_t1) & (s32)((~128)))); });
                    }
                else
                    if ((pp_ld_s32(0x80157238u) == 0))
                        {
                            ({ u32 _t2 = (p + 40 /*Ply.a28*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(fabsf(pp_ld_f32((c + 872 /*PCar.vx*/)))))); });
                            ({ u32 _t3 = (p + 44 /*Ply.a2C*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(fabsf(pp_ld_f32((c + 876 /*PCar.vy*/)))))); });
                            ({ u32 _t4 = (p + 48 /*Ply.a30*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(fabsf(pp_ld_f32((c + 880 /*PCar.vz*/)))))); });
                        }
                if ((0x1.e28c740000000p-2f < pp_ld_f32((p + 40 /*Ply.a28*/))))
                    {
                        (n = (s32)(1));
                    }
                if ((0x1.e28c740000000p-2f < pp_ld_f32((p + 44 /*Ply.a2C*/))))
                    {
                        (n++);
                    }
                if ((0x1.e28c740000000p-2f < pp_ld_f32((p + 48 /*Ply.a30*/))))
                    {
                        (n++);
                    }
                if (((n >= 2) && (0x1.921fb60000000p+1f <= ((s = (f32)((pp_ld_f32((p + 48 /*Ply.a30*/)) + ((pp_ld_f32((p + 40 /*Ply.a28*/)) + pp_ld_f32((p + 44 /*Ply.a2C*/)))))))))))
                    {
                        ({ u32 _t5 = (p + 0 /*Ply.flags*/); pp_st_s32(_t5, (s32)((s32)pp_ld_s32(_t5) & (s32)((~112)))); });
                        pp_func_800C1B60(idx, 5, 0);
                        pp_st_f32((p + 40 /*Ply.a28*/), 0x0.0p+0f);
                        pp_st_f32((p + 44 /*Ply.a2C*/), 0x0.0p+0f);
                        pp_st_f32((p + 48 /*Ply.a30*/), 0x0.0p+0f);
                    }
            }
        else
            if ((pp_ld_s32(0x80161360u) != 0))
                {
                    ({ u32 _t6 = (p + 0 /*Ply.flags*/); pp_st_s32(_t6, (s32)((s32)pp_ld_s32(_t6) | (s32)(128))); });
                    pp_st_f32((p + 40 /*Ply.a28*/), fabsf(pp_ld_f32((c + 872 /*PCar.vx*/))));
                    pp_st_f32((p + 44 /*Ply.a2C*/), fabsf(pp_ld_f32((c + 876 /*PCar.vy*/))));
                    pp_st_f32((p + 48 /*Ply.a30*/), fabsf(pp_ld_f32((c + 880 /*PCar.vz*/))));
                }
    }
}

/* camera_scene_manager @ 0x800C2BE0: mechanically ported by port.py */
void pp_camera_scene_manager(void)
{
    {
        u32 ply;
        u32 car;
        u32 hud;
        s32 i;
        s32 ok;
        u32 pdt;
        (pdt = (u32)(((u32)(((u32)(0x8002EB94u))))));
        if ((((s32)(pp_ld_s8(0x8013FECBu))) != 0))
            {
                (ok = (s32)(1));
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
                    {
                        if ((pp_ld_s32(((0x801569B8u + (u32)(i) * 124u) + 0 /*Ply.flags*/)) & 503))
                            {
                                pp_st_f32(0x8016139Cu, 0x0.0p+0f);
                                (ok = (s32)(0));
                            }
                    }
                if ((ok != 0))
                    {
                        ({ u32 _t1 = ((u32)(((u32)(0x8016139Cu)))); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32(pdt)))); });
                        if ((0x1.5851ec0000000p+1f <= pp_ld_f32(0x8016139Cu)))
                            {
                                pp_st_s32(0x80152738u, 1);
                            }
                    }
            }
        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16(0x8014A108u)))); (i++))
            {
                (ply = (u32)((0x801569B8u + (u32)(i) * 124u)));
                (car = (u32)((0x80152818u + (u32)(i) * 952u)));
                (hud = (u32)(((((u32)(0x8014A250u))) + (u32)(i) * 2056u)));
                if ((((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 496)) && (((s32)(pp_ld_s16((hud + 1016 /*HudRec.f3F8*/)))) != 0)))
                    {
                        ({ u32 _t2 = ((0x80152038u + (u32)(i) * 120u) + 96 /*Stunt.f60*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32(pdt)))); });
                    }
                if ((((((u32)(pp_ld_s32((ply + 0 /*Ply.flags*/)))) & 3230662655u)) && (((((s32)(pp_ld_s8((car + 856 /*PCar.f358*/)))) != 0) || (((s32)(pp_ld_s16((hud + 1732 /*HudRec.f6C4*/)))) != (-1))))))
                    {
                        pp_st_s32((ply + 0 /*Ply.flags*/), 352321536);
                    }
                else
                    {
                        pp_st_s32(0x80157238u, pp_st_s32(0x8015B248u, pp_st_s32(0x8015B258u, pp_st_s32(0x8015F730u, pp_st_s32(0x8015F728u, 0)))));
                        if ((((s32)(pp_ld_u16((hud + 1564 /*HudRec.s61C*/)))) != 8))
                            {
                                ({ u32 _t3 = 0x80157238u; s32 _o = pp_ld_s32(_t3); s32 _n = (s32)(_o + 1); pp_st_s32(_t3, _n); _o; });
                                ({ u32 _t4 = 0x8015B248u; s32 _o = pp_ld_s32(_t4); s32 _n = (s32)(_o + 1); pp_st_s32(_t4, _n); _o; });
                                ({ u32 _t5 = 0x8015F730u; s32 _o = pp_ld_s32(_t5); s32 _n = (s32)(_o + 1); pp_st_s32(_t5, _n); _o; });
                            }
                        if ((((s32)(pp_ld_u16((hud + 1566 /*HudRec.s61E*/)))) != 8))
                            {
                                ({ u32 _t6 = 0x80157238u; s32 _o = pp_ld_s32(_t6); s32 _n = (s32)(_o + 1); pp_st_s32(_t6, _n); _o; });
                                ({ u32 _t7 = 0x8015B258u; s32 _o = pp_ld_s32(_t7); s32 _n = (s32)(_o + 1); pp_st_s32(_t7, _n); _o; });
                                ({ u32 _t8 = 0x8015F730u; s32 _o = pp_ld_s32(_t8); s32 _n = (s32)(_o + 1); pp_st_s32(_t8, _n); _o; });
                            }
                        if ((((s32)(pp_ld_u16((hud + 1568 /*HudRec.s620*/)))) != 8))
                            {
                                ({ u32 _t9 = 0x80157238u; s32 _o = pp_ld_s32(_t9); s32 _n = (s32)(_o + 1); pp_st_s32(_t9, _n); _o; });
                                ({ u32 _t10 = 0x8015B248u; s32 _o = pp_ld_s32(_t10); s32 _n = (s32)(_o + 1); pp_st_s32(_t10, _n); _o; });
                                ({ u32 _t11 = 0x8015F728u; s32 _o = pp_ld_s32(_t11); s32 _n = (s32)(_o + 1); pp_st_s32(_t11, _n); _o; });
                            }
                        if ((((s32)(pp_ld_u16((hud + 1570 /*HudRec.s622*/)))) != 8))
                            {
                                ({ u32 _t12 = 0x80157238u; s32 _o = pp_ld_s32(_t12); s32 _n = (s32)(_o + 1); pp_st_s32(_t12, _n); _o; });
                                ({ u32 _t13 = 0x8015B258u; s32 _o = pp_ld_s32(_t13); s32 _n = (s32)(_o + 1); pp_st_s32(_t13, _n); _o; });
                                ({ u32 _t14 = 0x8015F728u; s32 _o = pp_ld_s32(_t14); s32 _n = (s32)(_o + 1); pp_st_s32(_t14, _n); _o; });
                            }
                        pp_st_s32(0x80161360u, (((pp_ld_s32(0x80157238u) < 3) && (((s32)(pp_ld_s8((car + 856 /*PCar.f358*/)))) == 0)) && (((s32)(pp_ld_s16((hud + 1732 /*HudRec.f6C4*/)))) == (-1))));
                        pp_st_f32((0x80161388u + (u32)(0) * 4u), fabsf(pp_ld_f32((car + 872 /*PCar.vx*/))));
                        pp_st_f32((0x80161388u + (u32)(1) * 4u), fabsf(pp_ld_f32((car + 876 /*PCar.vy*/))));
                        pp_st_f32((0x80161388u + (u32)(2) * 4u), fabsf(pp_ld_f32((car + 880 /*PCar.vz*/))));
                        pp_st_s32(0x80156BC8u, pp_st_s32(0x80156BD8u, pp_st_s32(0x80156CE4u, 0)));
                        if ((((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 16777216)) && (pp_ld_f32((car + 872 /*PCar.vx*/)) < 0x0.0p+0f)))
                            {
                                ({ u32 _t15 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t15, (s32)((u32)pp_ld_s32(_t15) & (u32)(4278190079u))); });
                                ({ u32 _t16 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t16, (s32)((s32)pp_ld_s32(_t16) | (s32)(33554432))); });
                                pp_st_s32(0x80156BC8u, 1);
                            }
                        else
                            if ((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 33554432))
                                {
                                    if ((pp_ld_f32((car + 872 /*PCar.vx*/)) >= 0x0.0p+0f))
                                        {
                                            ({ u32 _t17 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t17, (s32)((u32)pp_ld_s32(_t17) & (u32)(4261412863u))); });
                                            ({ u32 _t18 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t18, (s32)((s32)pp_ld_s32(_t18) | (s32)(16777216))); });
                                            pp_st_s32(0x80156BC8u, 1);
                                        }
                                }
                        if ((((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 67108864)) && (pp_ld_f32((car + 876 /*PCar.vy*/)) < 0x0.0p+0f)))
                            {
                                ({ u32 _t19 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t19, (s32)((u32)pp_ld_s32(_t19) & (u32)(4227858431u))); });
                                ({ u32 _t20 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t20, (s32)((s32)pp_ld_s32(_t20) | (s32)(134217728))); });
                                pp_st_s32(0x80156BD8u, 1);
                            }
                        else
                            if ((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 134217728))
                                {
                                    if ((pp_ld_f32((car + 876 /*PCar.vy*/)) >= 0x0.0p+0f))
                                        {
                                            ({ u32 _t21 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t21, (s32)((u32)pp_ld_s32(_t21) & (u32)(4160749567u))); });
                                            ({ u32 _t22 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t22, (s32)((s32)pp_ld_s32(_t22) | (s32)(67108864))); });
                                            pp_st_s32(0x80156BD8u, 1);
                                        }
                                }
                        if ((((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 268435456)) && (pp_ld_f32((car + 880 /*PCar.vz*/)) < 0x0.0p+0f)))
                            {
                                ({ u32 _t23 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t23, (s32)((u32)pp_ld_s32(_t23) & (u32)(4026531839u))); });
                                ({ u32 _t24 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t24, (s32)((s32)pp_ld_s32(_t24) | (s32)(536870912))); });
                                pp_st_s32(0x80156CE4u, 1);
                            }
                        else
                            if ((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 536870912))
                                {
                                    if ((pp_ld_f32((car + 880 /*PCar.vz*/)) >= 0x0.0p+0f))
                                        {
                                            ({ u32 _t25 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t25, (s32)((u32)pp_ld_s32(_t25) & (u32)(3758096383u))); });
                                            ({ u32 _t26 = (ply + 0 /*Ply.flags*/); pp_st_s32(_t26, (s32)((s32)pp_ld_s32(_t26) | (s32)(268435456))); });
                                            pp_st_s32(0x80156CE4u, 1);
                                        }
                                }
                        pp_func_800C2944(i);
                        pp_func_800C26C4(i);
                        pp_func_800C2430(i);
                        pp_func_800C2428(i);
                        pp_func_800C2420(i);
                        pp_func_800C2418(i);
                        pp_func_800C220C(i);
                        pp_func_800C2004(i);
                        if ((pp_ld_s32((ply + 0 /*Ply.flags*/)) & 503))
                            {
                                pp_st_f32((ply + 84 /*Ply.t54*/), (-0x1.0000000000000p+0f));
                            }
                        else
                            if ((pp_ld_s32(0x80157238u) >= 3))
                                {
                                    if ((pp_ld_s32(((0x80152038u + (u32)(i) * 120u) + 24 /*Stunt.count*/)) == 0))
                                        {
                                            pp_st_f32(((0x80152038u + (u32)(i) * 120u) + 96 /*Stunt.f60*/), 0x0.0p+0f);
                                        }
                                    if (((pp_ld_f32((ply + 84 /*Ply.t54*/)) == (-0x1.0000000000000p+0f)) && (pp_ld_s32(((0x80152038u + (u32)(i) * 120u) + 24 /*Stunt.count*/)) != 0)))
                                        {
                                            pp_st_f32((ply + 84 /*Ply.t54*/), pp_ld_f32(0x801543CCu));
                                        }
                                }
                        if (((pp_ld_s32(0x80157238u) >= 3) && (pp_ld_s32(((0x80152038u + (u32)(i) * 120u) + 24 /*Stunt.count*/)) != 0)))
                            {
                                if (((pp_ld_f32((ply + 56 /*Ply.t38*/)) != (-0x1.0000000000000p+0f)) && (((pp_ld_f32(0x801543CCu) - pp_ld_f32((ply + 56 /*Ply.t38*/)))) > ((f32)(1)))))
                                    {
                                        pp_st_f32((ply + 56 /*Ply.t38*/), (-0x1.0000000000000p+0f));
                                        pp_func_800C1B60(i, 11, 0);
                                    }
                            }
                        ({ u32 _t27 = (car + 232 /*PCar.fE8*/); pp_st_s32(_t27, (s32)((u32)pp_ld_s32(_t27) & (u32)(4293918719u))); });
                    }
            }
    }
}

PPRet pp_thunk_camera_scene_manager(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_scene_manager();
    return r;
}
const PPPortInfo pp_info_camera_scene_manager = { "camera_scene_manager", 0x800C2BE0u, "", 'v', 32, pp_thunk_camera_scene_manager, 'g' };
