/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E1F80
 *   ROM addr : 0x800E1F80   size: 1060 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E1F80.c (byte-matched; lock src/blob/func_800E1F80.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E1F80.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E1F80(u32 m);

/* func_800E1F80 @ 0x800E1F80: mechanically ported by port.py */
void pp_func_800E1F80(u32 m)
{
    PP_FRAME(_fp, 24);
    {
        u32 p;
        s32 i;
        s32 count;
        s32 mag;
        u32 mask;
        f32 d;
        (p = (u32)(pp_ld_u32((m + 1608 /*Car.push*/))));
        (count = (s32)(0));
        (mask = (u32)(((u32)(0))));
        (i = (s32)(0));
        (mag = (s32)((((((s32)(pp_ld_u16((p + 2 /*Push.flags*/)))) & 63488)) >> 11)));
        if ((((s32)(pp_ld_u16((p + 2 /*Push.flags*/)))) & 16))
            {
                (mag = (s32)((s32)mag * (s32)(8)));
                if ((mag > 50))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(0) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(1) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(2) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                        (d = (f32)((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((m + 544 /*Car.uv*/) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((m + 544 /*Car.uv*/) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32(((m + 544 /*Car.uv*/) + (u32)(2) * 4u))))));
                        (d = (f32)(((((f32)(mag)) * 0x1.7777780000000p+0f) - d)));
                        (d = (f32)((f32)d * (f32)(pp_ld_f32((m + 1472 /*Car.mass*/)))));
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * d));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * d));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * d));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 12))), pp_ai((u32)((_fp + 0))), pp_ai((u32)((m + 748 /*Car.bodyUV*/))));
                        ({ u32 _t1 = ((m + 292 /*Car.force*/) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))))); });
                        ({ u32 _t2 = ((m + 292 /*Car.force*/) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))))); });
                        ({ u32 _t3 = ((m + 292 /*Car.force*/) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))); });
                        return;
                    }
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((pp_ld_f32(((m + 1516 /*Car.tireLoad*/) + (u32)(i) * 4u)) <= 0x0.0p+0f))
                    {
                        if ((((s32)(pp_ld_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((m + 1440 /*Car.surface*/) + (u32)(i) * 2u))) * 24u) + 2 /*Surface.flags*/)))) & 48))
                            {
                                (count++);
                                (mask = (u32)((u32)mask | (u32)(((u32)((1 << ((i) & 31)))))));
                            }
                    }
            }
        if ((count >= 3))
            {
                if ((((s32)(pp_ld_u16((p + 2 /*Push.flags*/)))) & 32))
                    {
                        pp_call_v(0x800C1A00u, "ii", "func_800C1A00", 2, pp_ai((u32)(mag)), pp_ai((u32)((_fp + 0))));
                        ({ u32 _t4 = ((m + 556 /*Car.torque*/) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32((m + 1588 /*Car.scale*/)))))); });
                        ({ u32 _t5 = ((m + 556 /*Car.torque*/) + (u32)(2) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)((pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32((m + 1588 /*Car.scale*/)))))); });
                    }
                else
                    {
                        (d = (f32)(((((f32)(mag)) * 0x1.7777780000000p+0f) * pp_ld_f32((m + 1588 /*Car.scale*/)))));
                        ({ u32 _t6 = ((m + 556 /*Car.torque*/) + (u32)(0) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(((d * ((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(0) * 2u))))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f)))))); });
                        ({ u32 _t7 = ((m + 556 /*Car.torque*/) + (u32)(2) * 4u); pp_st_f32(_t7, (f32)((f32)pp_ld_f32(_t7) + (f32)(((d * ((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(2) * 2u))))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f)))))); });
                    }
                return;
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((((u32)(((1 << ((i) & 31))))) & mask))
                    {
                        if ((((s32)(pp_ld_u16((p + 2 /*Push.flags*/)))) & 32))
                            {
                                pp_call_v(0x800C1A00u, "ii", "func_800C1A00", 2, pp_ai((u32)(mag)), pp_ai((u32)((_fp + 0))));
                                pp_call_f(0x8008E0B8u, "i", "func_8008E0B8", 1, pp_ai((u32)((_fp + 0))));
                            }
                        else
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(0) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(1) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (((f32)(((s32)(pp_ld_s16(((p + 4 /*Push.dir*/) + (u32)(2) * 2u)))))) * ((0x1.0000000000000p+0f / 0x1.0000000000000p+14f))));
                            }
                        ({ u32 _t8 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t8, (f32)((f32)pp_ld_f32(_t8) * (f32)((0x1.e000000000000p+4f * pp_ld_f32((m + 1472 /*Car.mass*/)))))); });
                        ({ u32 _t9 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t9, (f32)((f32)pp_ld_f32(_t9) * (f32)((0x1.e000000000000p+4f * pp_ld_f32((m + 1472 /*Car.mass*/)))))); });
                        ({ u32 _t10 = ((_fp + 0) + (u32)(2) * 4u); pp_st_f32(_t10, (f32)((f32)pp_ld_f32(_t10) * (f32)((0x1.e000000000000p+4f * pp_ld_f32((m + 1472 /*Car.mass*/)))))); });
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)((m + 748 /*Car.bodyUV*/))));
                        if (i)
                            {
                            }
                        ({ u32 _t11 = (((m + 100 /*Car.wheelForce*/) + (u32)(i) * 12u) + (u32)(0) * 4u); pp_st_f32(_t11, (f32)((f32)pp_ld_f32(_t11) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))); });
                        ({ u32 _t12 = (((m + 100 /*Car.wheelForce*/) + (u32)(i) * 12u) + (u32)(1) * 4u); pp_st_f32(_t12, (f32)((f32)pp_ld_f32(_t12) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))))); });
                        ({ u32 _t13 = (((m + 100 /*Car.wheelForce*/) + (u32)(i) * 12u) + (u32)(2) * 4u); pp_st_f32(_t13, (f32)((f32)pp_ld_f32(_t13) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))))); });
                    }
            }
    }
}

PPRet pp_thunk_func_800E1F80(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E1F80((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E1F80 = { "func_800E1F80", 0x800E1F80u, "i", 'v', 32, pp_thunk_func_800E1F80, 'g' };
