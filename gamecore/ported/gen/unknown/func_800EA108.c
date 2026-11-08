/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EA108
 *   ROM addr : 0x800EA108   size: 468 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800E92C8/group.c (byte-matched; lock src/blob/groups/func_800E92C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800EA108.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800E92C8(u32 car, f32 ab, f32 AB, u32 camoff);
void pp_func_800EA108(u32 car, u32 pos, u32 uvs);

static /* func_800E92C8 @ 0x800E92C8: mechanically ported by port.py */
void pp_func_800E92C8(u32 car, f32 ab, f32 AB, u32 camoff)
{
    PP_FRAME(_fp, 80);
    {
        f32 A;
        f32 a;
        f32 B;
        f32 b;
        f32 fact;
        f32 magvel;
        s16 fixed_cam;
        s16 flag;
        s32 pl;
        (pl = (s32)(((s32)(pp_ld_s8((car + 860 /*Cr.player*/))))));
        if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 8))
            (magvel = (f32)(((f32)(0))));
        else
            (magvel = (f32)(sqrtf(((pp_ld_f32((car + 20 /*Cr.vx*/)) * pp_ld_f32((car + 20 /*Cr.vx*/))) + (pp_ld_f32((car + 28 /*Cr.vz*/)) * pp_ld_f32((car + 28 /*Cr.vz*/)))))));
        if ((magvel <= 0x1.9000000000000p+6f))
            {
                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), 0x0.0p+0f);
                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), AB);
                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (-ab));
                if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 8))
                    {
                        pp_st_f32(((_fp + 24) + (u32)(0) * 4u), pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)));
                        pp_st_f32(((_fp + 24) + (u32)(1) * 4u), pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)));
                        pp_st_f32(((_fp + 24) + (u32)(2) * 4u), pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)));
                    }
                else
                    pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((_fp + 24))))), pp_ai((u32)(((u32)((car + 44 /*Cr.m*/))))));
                pp_st_f32(((_fp + 24) + (u32)(1) * 4u), fabsf(pp_ld_f32(((_fp + 24) + (u32)(1) * 4u))));
            }
        if ((magvel > ((f32)(1))))
            {
                if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 4))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), pp_ld_f32((car + 172 /*Cr.f_ac*/)));
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), pp_ld_f32((car + 168 /*Cr.f_a8*/)));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), 0x0.0p+0f);
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((car + 44 /*Cr.m*/))))));
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
                    }
                else
                    {
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32((car + 20 /*Cr.vx*/)));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32((car + 24 /*Cr.vy*/)));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32((car + 28 /*Cr.vz*/)));
                        if ((ab < ((f32)(0))))
                            pp_st_f32(((_fp + 12) + (u32)(1) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((car + 44 /*Cr.m*/))))));
                        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), fabsf(pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))));
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((car + 44 /*Cr.m*/))))));
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), (-pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
                    }
                (fact = (f32)((ab / magvel)));
                ({ u32 _t1 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(fact))); });
                ({ u32 _t2 = ((_fp + 12) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(fact))); });
                ({ u32 _t3 = ((_fp + 12) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(fact))); });
                (a = (f32)(pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
                (b = (f32)(sqrtf(((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)))))));
                if ((b > 0x1.0624de0000000p-10f))
                    {
                        (A = (f32)((((-a) * AB) / ab)));
                        (fact = (f32)((((b - A)) / b)));
                        ({ u32 _t4 = ((_fp + 12) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) * (f32)(fact))); });
                        ({ u32 _t5 = ((_fp + 12) + (u32)(2) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) * (f32)(fact))); });
                    }
                (B = (f32)(((b * AB) / ab)));
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), fabsf((B - pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)))));
                if ((magvel < 0x1.9000000000000p+6f))
                    pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai((u32)((_fp + 24))), pp_ai((u32)((_fp + 12))), pp_ai((u32)(((s16)(3)))), pp_af(((f32)(1))), pp_af(0x1.9000000000000p+6f), pp_af(magvel), pp_ai((u32)((_fp + 12))));
            }
        else
            {
                pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32(((_fp + 24) + (u32)(0) * 4u)));
                pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32(((_fp + 24) + (u32)(1) * 4u)));
                pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32(((_fp + 24) + (u32)(2) * 4u)));
            }
        if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 8))
            pp_st_f32((0x80152720u + (u32)(pl) * 4u), 0x0.0p+0f);
        else
            if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 4))
                pp_st_f32((0x80152720u + (u32)(pl) * 4u), (0x1.0000000000000p+0f - (magvel / 0x1.9000000000000p+6f)));
            else
                if ((magvel < 0x1.9000000000000p+6f))
                    pp_st_f32((0x80152720u + (u32)(pl) * 4u), (0x1.0000000000000p+0f - (magvel * 0x1.47ae140000000p-7f)));
                else
                    pp_st_f32((0x80152720u + (u32)(pl) * 4u), 0x0.0p+0f);
        pp_st_f32((camoff + (u32)(0) * 4u), pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)));
        pp_st_f32((camoff + (u32)(1) * 4u), pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)));
        pp_st_f32((camoff + (u32)(2) * 4u), pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)));
    }
}

/* func_800EA108 @ 0x800EA108: mechanically ported by port.py */
void pp_func_800EA108(u32 car, u32 pos, u32 uvs)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 slot;
        (slot = (s32)(((s32)(pp_ld_s8((car + 860 /*Cr.player*/))))));
        pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)(pp_ld_s16((car + 246 /*Cr.s_f6*/)))), pp_ai((u32)(((u32)(pos)))), pp_ai((u32)(((u32)(uvs)))));
        pp_st_f32((0x80152708u + (u32)(slot) * 4u), 0x1.0a3d700000000p-3f);
        pp_func_800E92C8(car, ((f32)(30)), ((f32)(16)), (_fp + 12));
        for ((i = (s32)(0)); (i < 3); (i++))
            pp_st_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*Fx.v84*/) + (u32)(i) * 4u), (((pp_ld_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*Fx.v84*/) + (u32)(i) * 4u)) * ((0x1.0000000000000p+0f - pp_ld_f32((0x80152708u + (u32)(slot) * 4u))))) + (((pp_ld_f32((pos + (u32)(i) * 4u)) + pp_ld_f32(((_fp + 12) + (u32)(i) * 4u)))) * pp_ld_f32((0x80152708u + (u32)(slot) * 4u))))));
        for ((i = (s32)(0)); (i < 3); (i++))
            pp_st_f32(((_fp + 0) + (u32)(i) * 4u), (pp_ld_f32((pos + (u32)(i) * 4u)) - pp_ld_f32((((0x80150B70u + (u32)(slot) * 152u) + 132 /*Fx.v84*/) + (u32)(i) * 4u))));
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)(((0x80150B70u + (u32)(slot) * 152u) + 96 /*Fx.n60*/))))));
    }
}

PPRet pp_thunk_func_800EA108(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EA108((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EA108 = { "func_800EA108", 0x800EA108u, "iii", 'v', 32, pp_thunk_func_800EA108, 'g' };
