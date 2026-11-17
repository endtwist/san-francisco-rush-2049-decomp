/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EA108
 *   ROM addr : 0x800EA108   size: 468 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800E92C8/group.c (byte-matched; lock src/blob/groups/func_800E92C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/func_800EA108.c (see docs/058). */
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
        pl = pp_ld_s8(car + 860 /*Cr.player*/);
        if (pp_ld_s8(car + 861 /*Cr.mode*/) == 8)
            magvel = (f32)0;
        else
            magvel = sqrtf(pp_ld_f32(car + 20 /*Cr.vx*/) * pp_ld_f32(car + 20 /*Cr.vx*/) + pp_ld_f32(car + 28 /*Cr.vz*/) * pp_ld_f32(car + 28 /*Cr.vz*/));
        if (magvel <= 1.0e2f)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 1 * 4u, AB);
                pp_st_f32(_fp + 0 + 2 * 4u, -ab);
                if (pp_ld_s8(car + 861 /*Cr.mode*/) == 8)
                    {
                        pp_st_f32(_fp + 24 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u));
                        pp_st_f32(_fp + 24 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u));
                        pp_st_f32(_fp + 24 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u));
                    }
                else
                    pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(_fp + 24), pp_ai(car + 44 /*Cr.m*/));
                pp_st_f32(_fp + 24 + 1 * 4u, fabsf(pp_ld_f32(_fp + 24 + 1 * 4u)));
            }
        if (magvel > (f32)1)
            {
                if (pp_ld_s8(car + 861 /*Cr.mode*/) == 4)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 172 /*Cr.f_ac*/));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 168 /*Cr.f_a8*/));
                        pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 44 /*Cr.m*/));
                        pp_st_f32(_fp + 12 + 0 * 4u, -pp_ld_f32(_fp + 12 + 0 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, -pp_ld_f32(_fp + 12 + 2 * 4u));
                    }
                else
                    {
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(car + 20 /*Cr.vx*/));
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(car + 24 /*Cr.vy*/));
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(car + 28 /*Cr.vz*/));
                        if (ab < (f32)0)
                            pp_st_f32(_fp + 12 + 1 * 4u, -pp_ld_f32(_fp + 12 + 1 * 4u));
                        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(car + 44 /*Cr.m*/));
                        pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(_fp + 0 + 2 * 4u)));
                        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 44 /*Cr.m*/));
                        pp_st_f32(_fp + 12 + 0 * 4u, -pp_ld_f32(_fp + 12 + 0 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, -pp_ld_f32(_fp + 12 + 2 * 4u));
                    }
                fact = ab / magvel;
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) * fact);
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u) * fact);
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) * fact);
                a = pp_ld_f32(_fp + 12 + 1 * 4u);
                b = sqrtf(pp_ld_f32(_fp + 12 + 0 * 4u) * pp_ld_f32(_fp + 12 + 0 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u) * pp_ld_f32(_fp + 12 + 2 * 4u));
                if (b > 0.001f)
                    {
                        A = (-a * AB) / ab;
                        fact = (b - A) / b;
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u) * fact);
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u) * fact);
                    }
                B = (b * AB) / ab;
                pp_st_f32(_fp + 12 + 1 * 4u, fabsf(B - pp_ld_f32(_fp + 12 + 1 * 4u)));
                if (magvel < 1.0e2f)
                    pp_call_v(0x800CFDECu, "iiifffi", "func_800CFDEC", 7, pp_ai(_fp + 24), pp_ai(_fp + 12), pp_ai(3), pp_af((f32)1), pp_af(1.0e2f), pp_af(magvel), pp_ai(_fp + 12));
            }
        else
            {
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u));
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u));
            }
        if (pp_ld_s8(car + 861 /*Cr.mode*/) == 8)
            pp_st_f32(0x80152720u + (u32)pl * 4u, 0.0f);
        else
            if (pp_ld_s8(car + 861 /*Cr.mode*/) == 4)
                pp_st_f32(0x80152720u + (u32)pl * 4u, 1.0f - magvel / 1.0e2f);
            else
                if (magvel < 1.0e2f)
                    pp_st_f32(0x80152720u + (u32)pl * 4u, 1.0f - magvel * 0.01f);
                else
                    pp_st_f32(0x80152720u + (u32)pl * 4u, 0.0f);
        pp_st_f32(camoff + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(camoff + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(camoff + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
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
        slot = pp_ld_s8(car + 860 /*Cr.player*/);
        pp_call_v(0x8008D6FCu, "iii", "func_8008D6FC", 3, pp_ai((u32)pp_ld_s16(car + 246 /*Cr.s_f6*/)), pp_ai(pos), pp_ai(uvs));
        pp_st_f32(0x80152708u + (u32)slot * 4u, 0.13f);
        pp_func_800E92C8(car, (f32)30, (f32)16, _fp + 12);
        for (i = 0; i < 3; i++)
            pp_st_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u, pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u) * (1.0f - pp_ld_f32(0x80152708u + (u32)slot * 4u)) + (pp_ld_f32(pos + (u32)i * 4u) + pp_ld_f32(_fp + 12 + (u32)i * 4u)) * pp_ld_f32(0x80152708u + (u32)slot * 4u));
        for (i = 0; i < 3; i++)
            pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(pos + (u32)i * 4u) - pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u));
        pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(_fp + 0), pp_ai(0x80150B70u + (u32)slot * 152u + 96 /*Fx.n60*/));
    }
}

PPRet pp_thunk_func_800EA108(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EA108(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EA108 = { "func_800EA108", 0x800EA108u, "iii", 'v', 32, pp_thunk_func_800EA108, 'g' };
