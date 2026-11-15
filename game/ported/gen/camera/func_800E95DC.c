/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E95DC
 *   ROM addr : 0x800E95DC   size: 1684 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steady_camera/group.c (byte-matched; lock src/blob/groups/frontier_steady_camera/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E95DC.c (see docs/058). */
#include "pp_rt.h"

static void pp_func_800E92C8(u32 car, f32 ab, f32 AB, u32 camoff);
void pp_func_800E95DC(s16 mode, u32 car, u32 pos, s32 uvs);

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

/* func_800E95DC @ 0x800E95DC: mechanically ported by port.py */
void pp_func_800E95DC(s16 mode, u32 car, u32 pos, s32 uvs)
{
    PP_FRAME(_fp, 72);
    {
        s32 pl;
        (pl = (s32)(((s32)(pp_ld_s8((car + 860 /*Cr.player*/))))));
        if ((((s32)(mode)) == 0))
            {
                pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/), pp_ld_f32((pos + (u32)(0) * 4u)));
                pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/), pp_ld_f32((pos + (u32)(1) * 4u)));
                pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/), pp_ld_f32((pos + (u32)(2) * 4u)));
                pp_st_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(0) * 4u), pp_ld_f32((pos + (u32)(0) * 4u)));
                pp_st_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(1) * 4u), pp_ld_f32((pos + (u32)(1) * 4u)));
                pp_st_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(2) * 4u), pp_ld_f32((pos + (u32)(2) * 4u)));
                pp_st_f32(((_fp + 48) + (u32)(0) * 4u), pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(0) * 4u)));
                pp_st_f32(((_fp + 48) + (u32)(1) * 4u), pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(1) * 4u)));
                pp_st_f32(((_fp + 48) + (u32)(2) * 4u), pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(2) * 4u)));
                pp_st_f32((pos + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))));
                pp_st_f32((pos + (u32)(1) * 4u), (pp_ld_f32((pos + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))));
                pp_st_f32((pos + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))));
                pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai((u32)(((u32)(pos)))), pp_ai((u32)(((u32)(((0x80150B70u + (u32)(pl) * 152u) + 96 /*Fx.n60*/))))));
                pp_st_s16((0x8012E6C8u + (u32)(pl) * 2u), ((s16)(0)));
                pp_st_f32((0x8012E6E8u + (u32)(pl) * 4u), 0x0.0p+0f);
                return;
            }
        switch (((s32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u)))))
            {
                case 0:
                    pp_func_800E92C8(car, pp_ld_f32((0x801526F8u + (u32)(pl) * 4u)), pp_ld_f32((0x801526E0u + (u32)(pl) * 4u)), (_fp + 48));
                pp_st_f32(((_fp + 48) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (pp_ld_f32((pos + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/)) * (((0x1.99999a0000000p-4f * pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u))) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/)) * (((0x1.99999a0000000p-4f * pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u))) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/)) * (((0x1.99999a0000000p-4f * pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u))) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32(((_fp + 60) + (u32)(0) * 4u), (pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(0) * 4u)) - (pp_ld_f32(((car + 44 /*Cr.m*/) + (u32)(6) * 4u)) * 0x1.4000000000000p+5f)));
                pp_st_f32(((_fp + 60) + (u32)(1) * 4u), (pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(1) * 4u)) + 0x1.4000000000000p+2f));
                pp_st_f32(((_fp + 60) + (u32)(2) * 4u), (pp_ld_f32(((car + 8 /*Cr.pos*/) + (u32)(2) * 4u)) - (pp_ld_f32(((car + 44 /*Cr.m*/) + (u32)(8) * 4u)) * 0x1.4000000000000p+5f)));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32(((_fp + 60) + (u32)(0) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32(((_fp + 60) + (u32)(1) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32(((_fp + 60) + (u32)(2) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                break;
                case 1:
                    pp_func_800E92C8(car, pp_ld_f32((0x801526F8u + (u32)(pl) * 4u)), pp_ld_f32((0x801526E0u + (u32)(pl) * 4u)), (_fp + 48));
                pp_st_f32(((_fp + 48) + (u32)(0) * 4u), (pp_ld_f32((pos + (u32)(0) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (pp_ld_f32((pos + (u32)(1) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(2) * 4u), (pp_ld_f32((pos + (u32)(2) * 4u)) + pp_ld_f32(((_fp + 48) + (u32)(2) * 4u))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) - pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                pp_st_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/), (pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/)) * ((pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u)) / pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u))))));
                break;
                case 2:
                    pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai((u32)(((u32)(car)))));
                if ((!((pp_ld_s32(0x801174B4u) & 8))))
                    {
                        s32 v;
                        if ((pp_ld_s32((pp_ld_u32((pp_ld_u32((pp_ld_u32((car + 896 /*Cr.q*/)) + 72 /*Q.h*/)) + (u32)(0) * 4u)) + 44 /*HN.f2c*/)) != 0))
                            (v = (s32)(((s32)(((u8)pp_call_i(0x800CDE38u, "i", "func_800CDE38", 1, pp_ai((u32)(((u32)(pp_ld_u32((pp_ld_u32((car + 896 /*Cr.q*/)) + 72 /*Q.h*/))))))))))));
                        else
                            (v = (s32)(2));
                        pp_st_s8((car + 861 /*Cr.mode*/), ((s8)(v)));
                        pp_st_s8((car + 862 /*Cr.mode2*/), ((s8)(v)));
                        if ((((s32)(pp_ld_s8((car + 861 /*Cr.mode*/)))) == 1))
                            {
                                pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((car + 860 /*Cr.player*/))) * 12u) + 0 /*V3.x*/), ((f32)(0)));
                                pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((car + 860 /*Cr.player*/))) * 12u) + 4 /*V3.y*/), ((f32)(0)));
                                pp_st_f32(((0x801526A8u + (u32)(pp_ld_s8((car + 860 /*Cr.player*/))) * 12u) + 8 /*V3.z*/), ((f32)(0)));
                            }
                    }
                break;
            }
        if (((((s32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u)))) == 0) || (((s32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u)))) == 1)))
            {
                pp_st_f32(((_fp + 60) + (u32)(0) * 4u), (pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/)) + pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 0 /*V3.x*/))));
                pp_st_f32(((_fp + 60) + (u32)(1) * 4u), (pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/)) + pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 4 /*V3.y*/))));
                pp_st_f32(((_fp + 60) + (u32)(2) * 4u), (pp_ld_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/)) + pp_ld_f32((((_fp + 0) + (u32)(pl) * 12u) + 8 /*V3.z*/))));
                pp_st_f32(((_fp + 48) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 60) + (u32)(0) * 4u)) - pp_ld_f32((pos + (u32)(0) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 60) + (u32)(1) * 4u)) - pp_ld_f32((pos + (u32)(1) * 4u))));
                pp_st_f32(((_fp + 48) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 60) + (u32)(2) * 4u)) - pp_ld_f32((pos + (u32)(2) * 4u))));
                pp_st_f32((0x80152720u + (u32)(pl) * 4u), ((f32)(0)));
                pp_call_v(0x800E8D50u, "iiii", "func_800E8D50", 4, pp_ai((u32)(((u32)(car)))), pp_ai((u32)(((s32)(pos)))), pp_ai((u32)(uvs)), pp_ai((u32)((_fp + 48))));
                ({ u32 _t1 = (((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(1) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(0x1.0000000000000p+2f))); });
                ({ u32 _t2 = (0x8012E6E8u + (u32)(pl) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32(0x8002EB94u)))); });
                if ((pp_ld_f32((0x801108C8u + (u32)(pp_ld_s16((0x8012E6C8u + (u32)(pl) * 2u))) * 4u)) <= pp_ld_f32((0x8012E6E8u + (u32)(pl) * 4u))))
                    {
                        ({ u32 _t3 = (0x8012E6C8u + (u32)(pl) * 2u); s16 _o = pp_ld_s16(_t3); s16 _n = (s16)(_o + 1); pp_st_s16(_t3, _n); _o; });
                        pp_st_f32((0x8012E6E8u + (u32)(pl) * 4u), 0x0.0p+0f);
                        pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 0 /*V3.x*/), pp_ld_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(0) * 4u)));
                        pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 4 /*V3.y*/), pp_ld_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(1) * 4u)));
                        pp_st_f32(((0x8012E690u + (u32)(pl) * 12u) + 8 /*V3.z*/), pp_ld_f32((((0x80150B70u + (u32)(pl) * 152u) + 132 /*Fx.v84*/) + (u32)(2) * 4u)));
                    }
            }
    }
}

PPRet pp_thunk_func_800E95DC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E95DC((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E95DC = { "func_800E95DC", 0x800E95DCu, "iiii", 'v', 32, pp_thunk_func_800E95DC, 'g' };
