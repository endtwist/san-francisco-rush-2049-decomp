/*
 * surface_push_apply — applies a push from the surface under a car (boost or wind strip).
 *
 * m is the car body; its push record (car+0x648) gives a magnitude (flags bits
 * 11-15) and a direction (three s16 scaled by 1/16384, or a scene direction
 * when flag 0x20 is set). When flag 0x10 is set and the magnitude (x8) exceeds
 * 50 it adds a force that drives the car's speed along the direction towards
 * magnitude * 1.4667 (mass-scaled) and returns. Otherwise it counts the wheels
 * that carry no load and sit on a surface with flag 0x30: three or more of
 * them add x and z torque from the push, and fewer add a 30 * mass force to
 * each such wheel.
 *
 * ROM: 0x800E1F80 (1060 bytes)
 */
#include "pp_rt.h"

void pp_surface_push_apply(u32 m);

/* surface_push_apply @ 0x800E1F80 */
void pp_surface_push_apply(u32 m)
{
    PP_FRAME(_fp, 24);
    {
        u32 p;
        s32 i;
        s32 count;
        s32 mag;
        u32 mask;
        f32 d;
        p = pp_ld_u32(m + 1608 /*Car.push*/);
        count = 0;
        mask = 0;
        i = 0;
        mag = (pp_ld_u16(p + 2 /*Push.flags*/) & 63488) >> 11;
        if (pp_ld_u16(p + 2 /*Push.flags*/) & 16)
            {
                mag = mag * 8;
                if (mag > 50)
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 0 * 2u) * (1.0f / 16384.0f));
                        pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 1 * 2u) * (1.0f / 16384.0f));
                        pp_st_f32(_fp + 0 + 2 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 2 * 2u) * (1.0f / 16384.0f));
                        d = (pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(m + 544 /*Car.uv*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u) * pp_ld_f32(m + 544 /*Car.uv*/ + 1 * 4u)) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(m + 544 /*Car.uv*/ + 2 * 4u);
                        d = (f32)mag * 1.4666667f - d;
                        d = d * pp_ld_f32(m + 1472 /*Car.mass*/);
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * d);
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * d);
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * d);
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(m + 748 /*Car.bodyUV*/));
                        pp_st_f32(m + 292 /*Car.force*/ + 0 * 4u, pp_ld_f32(m + 292 /*Car.force*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
                        pp_st_f32(m + 292 /*Car.force*/ + 1 * 4u, pp_ld_f32(m + 292 /*Car.force*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
                        pp_st_f32(m + 292 /*Car.force*/ + 2 * 4u, pp_ld_f32(m + 292 /*Car.force*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
                        return;
                    }
            }
        for (i = 0; i < 4; i++)
            {
                if (pp_ld_f32(m + 1516 /*Car.tireLoad*/ + (u32)i * 4u) <= 0.0f)
                    {
                        if (pp_ld_u16(pp_ld_u32(0x801497F8u) + pp_ld_u16(m + 1440 /*Car.surface*/ + (u32)i * 2u) * 24u + 2 /*Surface.flags*/) & 48)
                            {
                                count++;
                                mask = mask | (u32)(1 << (i & 31));
                            }
                    }
            }
        if (count >= 3)
            {
                if (pp_ld_u16(p + 2 /*Push.flags*/) & 32)
                    {
                        pp_call_v(0x800C1A00u, "ii", "camera_scene_dir_get", 2, pp_ai((u32)mag), pp_ai(_fp + 0));
                        pp_st_f32(m + 556 /*Car.torque*/ + 0 * 4u, pp_ld_f32(m + 556 /*Car.torque*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u) * pp_ld_f32(m + 1588 /*Car.scale*/));
                        pp_st_f32(m + 556 /*Car.torque*/ + 2 * 4u, pp_ld_f32(m + 556 /*Car.torque*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u) * pp_ld_f32(m + 1588 /*Car.scale*/));
                    }
                else
                    {
                        d = ((f32)mag * 1.4666667f) * pp_ld_f32(m + 1588 /*Car.scale*/);
                        pp_st_f32(m + 556 /*Car.torque*/ + 0 * 4u, pp_ld_f32(m + 556 /*Car.torque*/ + 0 * 4u) + (d * (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 0 * 2u)) * (1.0f / 16384.0f));
                        pp_st_f32(m + 556 /*Car.torque*/ + 2 * 4u, pp_ld_f32(m + 556 /*Car.torque*/ + 2 * 4u) + (d * (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 2 * 2u)) * (1.0f / 16384.0f));
                    }
                return;
            }
        for (i = 0; i < 4; i++)
            {
                if ((u32)(1 << (i & 31)) & mask)
                    {
                        if (pp_ld_u16(p + 2 /*Push.flags*/) & 32)
                            {
                                pp_call_v(0x800C1A00u, "ii", "camera_scene_dir_get", 2, pp_ai((u32)mag), pp_ai(_fp + 0));
                                pp_call_f(0x8008E0B8u, "i", "vec3_normalize", 1, pp_ai(_fp + 0));
                            }
                        else
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 0 * 2u) * (1.0f / 16384.0f));
                                pp_st_f32(_fp + 0 + 1 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 1 * 2u) * (1.0f / 16384.0f));
                                pp_st_f32(_fp + 0 + 2 * 4u, (f32)(s32)pp_ld_s16(p + 4 /*Push.dir*/ + 2 * 2u) * (1.0f / 16384.0f));
                            }
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * (3.0e1f * pp_ld_f32(m + 1472 /*Car.mass*/)));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * (3.0e1f * pp_ld_f32(m + 1472 /*Car.mass*/)));
                        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * (3.0e1f * pp_ld_f32(m + 1472 /*Car.mass*/)));
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m + 748 /*Car.bodyUV*/));
                        if (i)
                            {
                            }
                        pp_st_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 0 * 4u, pp_ld_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
                        pp_st_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 1 * 4u, pp_ld_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 1 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u));
                        pp_st_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 2 * 4u, pp_ld_f32(m + 100 /*Car.wheelForce*/ + (u32)i * 12u + 2 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u));
                    }
            }
    }
}

PPRet pp_thunk_surface_push_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_surface_push_apply(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_surface_push_apply = { "surface_push_apply", 0x800E1F80u, "i", 'v', 32, pp_thunk_surface_push_apply, 'g' };
