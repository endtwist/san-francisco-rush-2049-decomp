/*
 * update_rear_camera — computes the chase camera's rear offset.
 *
 * For a car, a rear distance ab and a height AB it rotates the offset into the
 * car's frame and blends it with the car's velocity direction according to speed
 * (the full velocity effect below 100). It writes the offset into camoff and a
 * blend factor into 0x80152720[player].
 *
 * ROM: 0x800E92C8 (788 bytes)
 */
#include "pp_rt.h"

void pp_update_rear_camera(u32 car, f32 ab, f32 AB, u32 camoff);

/* update_rear_camera @ 0x800E92C8 */
void pp_update_rear_camera(u32 car, f32 ab, f32 AB, u32 camoff)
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
                    pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 24), pp_ai(car + 44 /*Cr.m*/));
                pp_st_f32(_fp + 24 + 1 * 4u, fabsf(pp_ld_f32(_fp + 24 + 1 * 4u)));
            }
        if (magvel > (f32)1)
            {
                if (pp_ld_s8(car + 861 /*Cr.mode*/) == 4)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 172 /*Cr.f_ac*/));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 168 /*Cr.f_a8*/));
                        pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
                        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 44 /*Cr.m*/));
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
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(car + 44 /*Cr.m*/));
                        pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(_fp + 0 + 2 * 4u)));
                        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 44 /*Cr.m*/));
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
                    pp_call_v(0x800CFDECu, "iiifffi", "interpolate", 7, pp_ai(_fp + 24), pp_ai(_fp + 12), pp_ai(3), pp_af((f32)1), pp_af(1.0e2f), pp_af(magvel), pp_ai(_fp + 12));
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

PPRet pp_thunk_update_rear_camera(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_update_rear_camera(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_update_rear_camera = { "update_rear_camera", 0x800E92C8u, "iffi", 'v', 32, pp_thunk_update_rear_camera, 'g' };
