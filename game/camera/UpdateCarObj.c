/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : UpdateCarObj
 *   ROM addr : 0x800EA2DC   size: 280 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/update_rear_camera/group.c (byte-matched; lock src/blob/groups/update_rear_camera/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/UpdateCarObj.c (see docs/058). */
#include "pp_rt.h"

static void pp_update_rear_camera(u32 car, f32 ab, f32 AB, u32 camoff);
void pp_UpdateCarObj(u32 car, u32 arg1, u32 arg2, s32 arg3);

static /* update_rear_camera @ 0x800E92C8: mechanically ported by port.py */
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

/* UpdateCarObj @ 0x800EA2DC: mechanically ported by port.py */
void pp_UpdateCarObj(u32 car, u32 arg1, u32 arg2, s32 arg3)
{
    PP_FRAME(_fp, 32);
    {
        s32 pl;
        pl = pp_ld_s8(car + 860 /*Cr.player*/);
        pp_call_v(0x800E8CB8u, "iii", "car_matrix_frame_scale", 3, pp_ai(car), pp_ai(arg1), pp_ai(arg2));
        if (pp_ld_s8(car + 861 /*Cr.mode*/) == 10)
            {
                pp_update_rear_camera(car, -pp_ld_f32(0x801526F8u + (u32)pl * 4u), pp_ld_f32(0x801526E0u + (u32)pl * 4u), _fp + 20);
            }
        else
            {
                pp_update_rear_camera(car, pp_ld_f32(0x801526F8u + (u32)pl * 4u), pp_ld_f32(0x801526E0u + (u32)pl * 4u), _fp + 20);
            }
        pp_call_v(0x800E8D50u, "iiii", "cam_view_follow", 4, pp_ai(car), pp_ai((u32)arg3), pp_ai(0), pp_ai(_fp + 20));
    }
}

PPRet pp_thunk_UpdateCarObj(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_UpdateCarObj(a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_UpdateCarObj = { "UpdateCarObj", 0x800EA2DCu, "iiii", 'v', 32, pp_thunk_UpdateCarObj, 'g' };
