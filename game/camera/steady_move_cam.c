/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : steady_move_cam
 *   ROM addr : 0x800E95DC   size: 1684 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steady_camera/group.c (byte-matched; lock src/blob/groups/frontier_steady_camera/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/steady_move_cam.c (see docs/058). */
#include "pp_rt.h"

static void pp_update_rear_camera(u32 car, f32 ab, f32 AB, u32 camoff);
void pp_steady_move_cam(s16 mode, u32 car, u32 pos, s32 uvs);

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

/* steady_move_cam @ 0x800E95DC: mechanically ported by port.py */
void pp_steady_move_cam(s16 mode, u32 car, u32 pos, s32 uvs)
{
    PP_FRAME(_fp, 72);
    {
        s32 pl;
        pl = pp_ld_s8(car + 860 /*Cr.player*/);
        if (mode == 0)
            {
                pp_st_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(pos + 0 * 4u));
                pp_st_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(pos + 1 * 4u));
                pp_st_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(pos + 2 * 4u));
                pp_st_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 0 * 4u, pp_ld_f32(pos + 0 * 4u));
                pp_st_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 1 * 4u, pp_ld_f32(pos + 1 * 4u));
                pp_st_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 2 * 4u, pp_ld_f32(pos + 2 * 4u));
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 0 * 4u));
                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 1 * 4u));
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 2 * 4u));
                pp_st_f32(pos + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
                pp_st_f32(pos + 1 * 4u, pp_ld_f32(pos + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u));
                pp_st_f32(pos + 2 * 4u, pp_ld_f32(pos + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
                pp_call_v(0x8008B4C4u, "ii", "vector_normalize_length", 2, pp_ai(pos), pp_ai(0x80150B70u + (u32)pl * 152u + 96 /*Fx.n60*/));
                pp_st_s16(0x8012E6C8u + (u32)pl * 2u, 0);
                pp_st_f32(0x8012E6E8u + (u32)pl * 4u, 0.0f);
                return;
            }
        switch ((s32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u))
            {
                case 0:
                    pp_update_rear_camera(car, pp_ld_f32(0x801526F8u + (u32)pl * 4u), pp_ld_f32(0x801526E0u + (u32)pl * 4u), _fp + 48);
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) + pp_ld_f32(_fp + 48 + 0 * 4u));
                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(pos + 1 * 4u) + pp_ld_f32(_fp + 48 + 1 * 4u));
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(pos + 2 * 4u) + pp_ld_f32(_fp + 48 + 2 * 4u));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 48 + 0 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 48 + 2 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/) * ((0.1f * pp_ld_f32(0x8012E6E8u + (u32)pl * 4u)) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/) * ((0.1f * pp_ld_f32(0x8012E6E8u + (u32)pl * 4u)) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/) * ((0.1f * pp_ld_f32(0x8012E6E8u + (u32)pl * 4u)) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 60 + 0 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 0 * 4u) - pp_ld_f32(car + 44 /*Cr.m*/ + 6 * 4u) * 4.0e1f);
                pp_st_f32(_fp + 60 + 1 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 1 * 4u) + 5.0f);
                pp_st_f32(_fp + 60 + 2 * 4u, pp_ld_f32(car + 8 /*Cr.pos*/ + 2 * 4u) - pp_ld_f32(car + 44 /*Cr.m*/ + 8 * 4u) * 4.0e1f);
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 60 + 0 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 60 + 1 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 60 + 2 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                break;
                case 1:
                    pp_update_rear_camera(car, pp_ld_f32(0x801526F8u + (u32)pl * 4u), pp_ld_f32(0x801526E0u + (u32)pl * 4u), _fp + 48);
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) + pp_ld_f32(_fp + 48 + 0 * 4u));
                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(pos + 1 * 4u) + pp_ld_f32(_fp + 48 + 1 * 4u));
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(pos + 2 * 4u) + pp_ld_f32(_fp + 48 + 2 * 4u));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 48 + 0 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 48 + 1 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 48 + 2 * 4u) - pp_ld_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                pp_st_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/) * (pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) / pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u)));
                break;
                case 2:
                    pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(car));
                if (!(pp_ld_s32(0x801174B4u) & 8))
                    {
                        s32 v;
                        if (pp_ld_s32(pp_ld_u32(pp_ld_u32(pp_ld_u32(car + 896 /*Cr.q*/) + 72 /*Q.h*/) + 0 * 4u) + 44 /*HN.f2c*/) != 0)
                            v = (u8)pp_call_i(0x800CDE38u, "i", "profile_view_get", 1, pp_ai(pp_ld_u32(pp_ld_u32(car + 896 /*Cr.q*/) + 72 /*Q.h*/)));
                        else
                            v = 2;
                        pp_st_s8(car + 861 /*Cr.mode*/, (s8)v);
                        pp_st_s8(car + 862 /*Cr.mode2*/, (s8)v);
                        if (pp_ld_s8(car + 861 /*Cr.mode*/) == 1)
                            {
                                pp_st_f32(0x801526A8u + (u32)pp_ld_s8(car + 860 /*Cr.player*/) * 12u + 0 /*V3.x*/, (f32)0);
                                pp_st_f32(0x801526A8u + (u32)pp_ld_s8(car + 860 /*Cr.player*/) * 12u + 4 /*V3.y*/, (f32)0);
                                pp_st_f32(0x801526A8u + (u32)pp_ld_s8(car + 860 /*Cr.player*/) * 12u + 8 /*V3.z*/, (f32)0);
                            }
                    }
                break;
            }
        if (pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) == 0 || pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) == 1)
            {
                pp_st_f32(_fp + 60 + 0 * 4u, pp_ld_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/) + pp_ld_f32(_fp + 0 + (u32)pl * 12u + 0 /*V3.x*/));
                pp_st_f32(_fp + 60 + 1 * 4u, pp_ld_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/) + pp_ld_f32(_fp + 0 + (u32)pl * 12u + 4 /*V3.y*/));
                pp_st_f32(_fp + 60 + 2 * 4u, pp_ld_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/) + pp_ld_f32(_fp + 0 + (u32)pl * 12u + 8 /*V3.z*/));
                pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 60 + 0 * 4u) - pp_ld_f32(pos + 0 * 4u));
                pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 60 + 1 * 4u) - pp_ld_f32(pos + 1 * 4u));
                pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 60 + 2 * 4u) - pp_ld_f32(pos + 2 * 4u));
                pp_st_f32(0x80152720u + (u32)pl * 4u, (f32)0);
                pp_call_v(0x800E8D50u, "iiii", "cam_view_follow", 4, pp_ai(car), pp_ai((u32)(s32)pos), pp_ai((u32)uvs), pp_ai(_fp + 48));
                pp_st_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 1 * 4u, pp_ld_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 1 * 4u) + 4.0f);
                pp_st_f32(0x8012E6E8u + (u32)pl * 4u, pp_ld_f32(0x8012E6E8u + (u32)pl * 4u) + pp_ld_f32(0x8002EB94u));
                if (pp_ld_f32(0x801108C8u + (u32)pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) * 4u) <= pp_ld_f32(0x8012E6E8u + (u32)pl * 4u))
                    {
                        pp_st_s16(0x8012E6C8u + (u32)pl * 2u, (s16)(pp_ld_s16(0x8012E6C8u + (u32)pl * 2u) + 1));
                        pp_st_f32(0x8012E6E8u + (u32)pl * 4u, 0.0f);
                        pp_st_f32(0x8012E690u + (u32)pl * 12u + 0 /*V3.x*/, pp_ld_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 0 * 4u));
                        pp_st_f32(0x8012E690u + (u32)pl * 12u + 4 /*V3.y*/, pp_ld_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 1 * 4u));
                        pp_st_f32(0x8012E690u + (u32)pl * 12u + 8 /*V3.z*/, pp_ld_f32(0x80150B70u + (u32)pl * 152u + 132 /*Fx.v84*/ + 2 * 4u));
                    }
            }
    }
}

PPRet pp_thunk_steady_move_cam(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_steady_move_cam((s16)a[0].v.i, a[1].v.i, a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_steady_move_cam = { "steady_move_cam", 0x800E95DCu, "iiii", 'v', 32, pp_thunk_steady_move_cam, 'g' };
