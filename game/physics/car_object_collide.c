/*
 * car_object_collide — collision response between a car and a moving
 * collision body.
 *
 * Puts the car's position relative to the body in the body's frame and
 * checks it against the body's x and z limits (inside both: the car is
 * overlapping the box). With the flag at car+0x640 set and the car inside,
 * it calls car_push_apply and stops. Otherwise it builds a force: along
 * x and z a spring-like term from the relative velocity (x2500, clamped
 * to +/-4000) and, when beside the box, a penetration term; along y 100
 * times the relative velocity. The force is carried back into the car
 * frame, scaled by the body's mass over the mean of both masses, and
 * subtracted from the car's force at +0x124. The flag at +0x640 is then
 * set, unless already set, game mode 0x8014A110 is 6 or the car's record
 * state is 2, when 0x8017A634 is 1, is 2 for a mode-2 car, or the force
 * exceeds 0.8 of the car value at +0x63C.
 *
 * ROM: 0x800FD9F8 (1424 bytes)
 */
#include "pp_rt.h"

void pp_car_object_collide(s32 arg0, u32 m, u32 m2, u32 dir, u32 pos);


void pp_car_object_collide(s32 arg0, u32 m, u32 m2, u32 dir, u32 pos)
{
    PP_FRAME(_fp, 64);
    {
        f32 mass;
        f32 scale;
        s32 behind;
        s32 flag;
        s32 beside;
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m + 1940 /*.RWR*/ + 0 * 4u) - pp_ld_f32(m2 + 40 /*.RWR*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m + 1940 /*.RWR*/ + 1 * 4u) - pp_ld_f32(m2 + 40 /*.RWR*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m + 1940 /*.RWR*/ + 2 * 4u) - pp_ld_f32(m2 + 40 /*.RWR*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m2 + 4 /*.UV*/ + 0 * 12u));
        behind = pp_ld_f32(_fp + 48 + 2 * 4u) < pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 2 * 4u) && pp_ld_f32(_fp + 48 + 2 * 4u) > pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 3 * 4u);
        beside = pp_ld_f32(_fp + 48 + 0 * 4u) < pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 1 * 4u) && pp_ld_f32(_fp + 48 + 0 * 4u) > pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 0 * 4u);
        if (behind && beside && pp_ld_s8(m + 1600 /*.unk640*/))
            {
                pp_call_v(0x800FD8DCu, "ii", "car_push_apply", 2, pp_ai(m), pp_ai(dir));
                return;
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m + 1928 /*.RWV*/ + 0 * 4u) - pp_ld_f32(m2 + 52 /*.RWV*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m + 1928 /*.RWV*/ + 1 * 4u) - pp_ld_f32(m2 + 52 /*.RWV*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m + 1928 /*.RWV*/ + 2 * 4u) - pp_ld_f32(m2 + 52 /*.RWV*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 36), pp_ai(m2 + 4 /*.UV*/ + 0 * 12u));
        if (behind && !beside)
            {
                pp_st_f32(_fp + 0 + 2 * 4u, (f32)0.0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * 2.5e3f);
                if (pp_ld_f32(pos + 2 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 2 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 2 * 4u, -4.0e3f);
                            }
                        if (beside)
                            {
                                pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(pos + 2 * 4u) - pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 2 * 4u));
                                ({ u32 _t1 = _fp + 12 + 2 * 4u; pp_st_f32(_t1, pp_ld_f32(_t1) * (1.0e4f * fabsf(pp_ld_f32(_fp + 12 + 2 * 4u)))); });
                                if (pp_ld_f32(_fp + 12 + 2 * 4u) < pp_ld_f32(_fp + 0 + 2 * 4u))
                                    {
                                        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
                                    }
                            }
                    }
                else
                    if (pp_ld_f32(pos + 2 * 4u) < 0.0f)
                        {
                            if (pp_ld_f32(_fp + 0 + 2 * 4u) < 4.0e3f)
                                {
                                    pp_st_f32(_fp + 0 + 2 * 4u, 4.0e3f);
                                }
                            if (beside)
                                {
                                    pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(pos + 2 * 4u) - pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 3 * 4u));
                                    ({ u32 _t2 = _fp + 12 + 2 * 4u; pp_st_f32(_t2, pp_ld_f32(_t2) * (1.0e4f * fabsf(pp_ld_f32(_fp + 12 + 2 * 4u)))); });
                                    if (pp_ld_f32(_fp + 12 + 2 * 4u) > pp_ld_f32(_fp + 0 + 2 * 4u))
                                        {
                                            pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 12 + 2 * 4u));
                                        }
                                }
                        }
            }
        if (beside && !behind)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)0.0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * 2.5e3f);
                if (pp_ld_f32(pos + 0 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, -4.0e3f);
                            }
                        if (behind)
                            {
                                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 1 * 4u));
                                ({ u32 _t3 = _fp + 12 + 0 * 4u; pp_st_f32(_t3, pp_ld_f32(_t3) * (2.0e4f * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
                                if (pp_ld_f32(_fp + 12 + 0 * 4u) < pp_ld_f32(_fp + 0 + 0 * 4u))
                                    {
                                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                                    }
                            }
                    }
                else
                    if (pp_ld_f32(pos + 0 * 4u) < 0.0f)
                        {
                            if (pp_ld_f32(_fp + 0 + 0 * 4u) < 4.0e3f)
                                {
                                    pp_st_f32(_fp + 0 + 0 * 4u, 4.0e3f);
                                }
                            if (behind)
                                {
                                    pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 0 /*.BODYR*/ + 0 * 4u));
                                    ({ u32 _t4 = _fp + 12 + 0 * 4u; pp_st_f32(_t4, pp_ld_f32(_t4) * (2.0e4f * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
                                    if (pp_ld_f32(_fp + 12 + 0 * 4u) > pp_ld_f32(_fp + 0 + 0 * 4u))
                                        {
                                            pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                                        }
                                }
                        }
            }
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * 1.0e2f);
        mass = (pp_ld_f32(m + 1476 /*.mass*/) + pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 28 /*.mass*/)) * 0.5f;
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m2 + 4 /*.UV*/ + 0 * 12u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m + 1952 /*.UV*/ + 0 * 12u));
        scale = pp_ld_f32(pp_ld_u32(m2 + 0 /*.body*/) + 28 /*.mass*/) / mass;
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) * scale);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) * scale);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) * scale);
        pp_st_f32(m + 292 /*.CENTERFORCE*/ + 0 * 4u, pp_ld_f32(m + 292 /*.CENTERFORCE*/ + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
        pp_st_f32(m + 292 /*.CENTERFORCE*/ + 1 * 4u, pp_ld_f32(m + 292 /*.CENTERFORCE*/ + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u));
        pp_st_f32(m + 292 /*.CENTERFORCE*/ + 2 * 4u, pp_ld_f32(m + 292 /*.CENTERFORCE*/ + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
        flag = pp_ld_s8(m + 1996 /*.unk7CC*/) == 2;
        if (pp_ld_s8(0x8017A634u) == 1 || (pp_ld_s8(0x8017A634u) == 2 && flag) || pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(_fp + 48)) > pp_ld_f32(m + 1596 /*.unk63C*/) * 0.8f)
            {
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(m + 1600 /*.unk640*/) == 0 && pp_ld_s8(0x80152818u + (u32)pp_ld_s16(m + 1990 /*.net_node*/) * 952u + 857 /*.unk359*/) != 2)
                    {
                        pp_st_s8(m + 1600 /*.unk640*/, 1);
                    }
            }
    }
}

PPRet pp_thunk_car_object_collide(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_object_collide((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_car_object_collide = { "car_object_collide", 0x800FD9F8u, "iiiii", 'v', 32, pp_thunk_car_object_collide, 'g' };
