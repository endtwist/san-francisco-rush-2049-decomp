/*
 * DeathCam — camera view 4, the death and crash camera.
 *
 * Steps the camera eye toward the car through update_rear_camera, which turns
 * a rear offset (ab behind, AB above) into the car frame, blends it with the
 * car's velocity direction by speed and writes the result into the offset
 * vector camoff and a blend factor in 0x80152720[player]. This file holds a
 * private copy of update_rear_camera.
 *
 * ROM: 0x800EA108 (468 bytes)  DeathCam
 * ROM: 0x800E92C8 (788 bytes)  update_rear_camera
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static void pp_update_rear_camera(u32 car, f32 ab, f32 AB, u32 camoff);
void pp_DeathCam(u32 car, u32 pos, u32 uvs);

static /* update_rear_camera @ 0x800E92C8 */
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
                    vec3_mul_mat3(_fp + 0, _fp + 24, car + 44 /*Cr.m*/);
                pp_st_f32(_fp + 24 + 1 * 4u, fabsf(pp_ld_f32(_fp + 24 + 1 * 4u)));
            }
        if (magvel > (f32)1)
            {
                if (pp_ld_s8(car + 861 /*Cr.mode*/) == 4)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(car + 172 /*Cr.f_ac*/));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(car + 168 /*Cr.f_a8*/));
                        pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
                        vec3_mul_mat3(_fp + 0, _fp + 12, car + 44 /*Cr.m*/);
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
                        mat3_mul_vec3(_fp + 12, _fp + 0, car + 44 /*Cr.m*/);
                        pp_st_f32(_fp + 0 + 2 * 4u, fabsf(pp_ld_f32(_fp + 0 + 2 * 4u)));
                        vec3_mul_mat3(_fp + 0, _fp + 12, car + 44 /*Cr.m*/);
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
                    interpolate(_fp + 24, _fp + 12, 3, (f32)1, 1.0e2f, magvel, _fp + 12);
            }
        else
            {
                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 24 + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 24 + 1 * 4u));
                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 24 + 2 * 4u));
            }
        if (pp_ld_s8(car + 861 /*Cr.mode*/) == 8)
            ST(rear_view_blend, pl, blend, 0.0f);
        else
            if (pp_ld_s8(car + 861 /*Cr.mode*/) == 4)
                ST(rear_view_blend, pl, blend, 1.0f - magvel / 1.0e2f);
            else
                if (magvel < 1.0e2f)
                    ST(rear_view_blend, pl, blend, 1.0f - magvel * 0.01f);
                else
                    ST(rear_view_blend, pl, blend, 0.0f);
        pp_st_f32(camoff + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(camoff + 1 * 4u, pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(camoff + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
    }
}

/* DeathCam @ 0x800EA108 */
void pp_DeathCam(u32 car, u32 pos, u32 uvs)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        s32 j;
        s32 slot;
        slot = pp_ld_s8(car + 860 /*Cr.player*/);
        scene_node_pose_set(LDR(CarData, car, pose_node), pos, uvs);
        pp_st_f32(0x80152708u + (u32)slot * 4u, 0.13f);
        pp_update_rear_camera(car, (f32)30, (f32)16, _fp + 12);
        for (i = 0; i < 3; i++)
            pp_st_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u, pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u) * (1.0f - pp_ld_f32(0x80152708u + (u32)slot * 4u)) + (pp_ld_f32(pos + (u32)i * 4u) + pp_ld_f32(_fp + 12 + (u32)i * 4u)) * pp_ld_f32(0x80152708u + (u32)slot * 4u));
        for (i = 0; i < 3; i++)
            pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(pos + (u32)i * 4u) - pp_ld_f32(0x80150B70u + (u32)slot * 152u + 132 /*Fx.v84*/ + (u32)i * 4u));
        LookInDir(_fp + 0, 0x80150B70u + (u32)slot * 152u + 96 /*Fx.n60*/);
    }
}

PPRet pp_thunk_DeathCam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_DeathCam(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_DeathCam = { "DeathCam", 0x800EA108u, "iii", 'v', 32, pp_thunk_DeathCam, 'g' };
