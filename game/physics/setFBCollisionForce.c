/*
 * setFBCollisionForce — car-to-car contact force for one corner hit.
 *
 * m1 and m2 are the two car bodies and pos is the contact point in m2's frame.
 * The relative position and velocity are rotated into m2's frame; if the
 * contact lies inside m2's body box both ways it calls ForceApart instead.
 * Otherwise it builds a force from the relative velocity (x/z clamped to
 * +-4000, a 20000 * |overlap| spring term at the box edge, y = 100 * velocity),
 * splits it by the mass ratio and applies it as opposite centre forces on the
 * two cars. A hard hit sets each body's damage flag (+0x640). In battle mode
 * (game_mode 6) a car carrying the attack state (0x384 == 5) hitting an
 * opposing-team car with its charge timer at zero or below sets the timer to
 * 1/3, takes one off its counter and calls the battle hit function 0x8038D3A4.
 *
 * ROM: 0x800CE358 (2356 bytes)
 */
#include "pp_rt.h"

void pp_setFBCollisionForce(u32 m, u32 m1, u32 m2, u32 dir, u32 pos);

/* menu_options_screen @ 0x800CE358 */
void pp_setFBCollisionForce(u32 m, u32 m1, u32 m2, u32 dir, u32 pos)
{
    PP_FRAME(_fp, 72);
    {
        f32 mass;
        f32 scale;
        s32 beside;
        s32 behind;
        s32 flag;
        s32 k;
        s32 time;
        u32 c1;
        u32 c2;
        c1 = 0x80152818u + (u32)pp_ld_s16(m1 + 1990 /*Model.slot*/) * 952u;
        c2 = 0x80152818u + (u32)pp_ld_s16(m2 + 1990 /*Model.slot*/) * 952u;
        if (pp_ld_s16(m1 + 1990 /*Model.slot*/) >= 0 && pp_ld_s16(m2 + 1990 /*Model.slot*/) >= 0 && pp_ld_s32(0x8014A110u) != 6)
            {
                if (pp_ld_s8(c1 + 863 /*Car.unk35F*/))
                    {
                        pp_st_s8(m2 + 1600 /*Model.unk640*/, 1);
                        pp_st_s8(c1 + 863 /*Car.unk35F*/, 0);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 0 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 0 * 4u) * 0.5f);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 1 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 1 * 4u) * 0.5f);
                        pp_st_f32(m2 + 544 /*Model.unk220*/ + 2 * 4u, pp_ld_f32(m2 + 544 /*Model.unk220*/ + 2 * 4u) * 0.5f);
                    }
                if (pp_ld_s8(c2 + 863 /*Car.unk35F*/))
                    {
                        pp_st_s8(m1 + 1600 /*Model.unk640*/, 1);
                        pp_st_s8(c2 + 863 /*Car.unk35F*/, 0);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 0 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 0 * 4u) * 0.5f);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 1 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 1 * 4u) * 0.5f);
                        pp_st_f32(m1 + 544 /*Model.unk220*/ + 2 * 4u, pp_ld_f32(m1 + 544 /*Model.unk220*/ + 2 * 4u) * 0.5f);
                    }
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 0 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 1 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 2 * 4u) - pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        beside = pp_ld_f32(_fp + 48 + 2 * 4u) < pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 0 * 12u + 2 * 4u) && pp_ld_f32(_fp + 48 + 2 * 4u) > pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 3 * 12u + 2 * 4u);
        behind = pp_ld_f32(_fp + 48 + 0 * 4u) < pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 0 * 12u + 0 * 4u) && pp_ld_f32(_fp + 48 + 0 * 4u) > pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 3 * 12u + 0 * 4u);
        if (pp_ld_s32(0x8014A110u) == 6 && pp_ld_s8(0x8012E67Cu + (u32)pp_ld_s8(c1 + 859 /*Car.unk35B*/) * 1u) != pp_ld_s8(0x8012E67Cu + (u32)pp_ld_s8(c2 + 859 /*Car.unk35B*/) * 1u))
            {
                if (pp_ld_s8(c1 + 900 /*Car.unk384*/) == 5 && pp_ld_s16(m2 + 1732 /*Model.unk6C4*/) == -1 && pp_ld_f32(c1 + 940 /*Car.unk3AC*/) <= (f32)0 && pp_ld_s8(c2 + 856 /*Car.unk358*/) == 0)
                    {
                        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 0 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 0 * 4u));
                        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 1 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 1 * 4u));
                        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m2 + 1940 /*Model.RWR*/ + 2 * 4u) - pp_ld_f32(m1 + 1940 /*Model.RWR*/ + 2 * 4u));
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 60), pp_ai(m1 + 1952 /*Model.UV*/ + 0 * 12u));
                        if (pp_ld_f32(_fp + 60 + 2 * 4u) > 2.25f)
                            {
                                pp_st_f32(c1 + 940 /*Car.unk3AC*/, 0.3333333f);
                                pp_st_s8(c1 + 901 /*Car.unk385*/, (s8)(pp_ld_s8(c1 + 901 /*Car.unk385*/) - 1));
                                time = 160;
                                time = (s32)((f32)time + pp_ld_f32(m1 + 1008 /*Model.unk3F0*/) * 7.0f);
                                pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(c1), pp_ai(c2), pp_ai((u32)time));
                            }
                    }
                else
                    if (pp_ld_s8(c2 + 900 /*Car.unk384*/) == 5 && pp_ld_s16(m1 + 1732 /*Model.unk6C4*/) == -1 && pp_ld_f32(c2 + 940 /*Car.unk3AC*/) <= (f32)0 && pp_ld_s8(c1 + 856 /*Car.unk358*/) == 0)
                        {
                            if (pp_ld_f32(_fp + 48 + 2 * 4u) > 2.25f)
                                {
                                    pp_st_f32(c2 + 940 /*Car.unk3AC*/, 0.3333333f);
                                    pp_st_s8(c2 + 901 /*Car.unk385*/, (s8)(pp_ld_s8(c2 + 901 /*Car.unk385*/) - 1));
                                    time = 160;
                                    time = (s32)((f32)time + pp_ld_f32(m2 + 1008 /*Model.unk3F0*/) * 7.0f);
                                    pp_call_v(0x8038D3A4u, "iii", "func_8038D3A4", 3, pp_ai(c2), pp_ai(c1), pp_ai((u32)time));
                                }
                        }
            }
        if (beside && behind)
            {
                pp_call_v(0x800CE1ECu, "iiii", "ForceApart", 4, pp_ai(m), pp_ai(m1), pp_ai(m2), pp_ai(dir));
                return;
            }
        pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 0 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 0 * 4u));
        pp_st_f32(_fp + 12 + 1 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 1 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 1 * 4u));
        pp_st_f32(_fp + 12 + 2 * 4u, pp_ld_f32(m1 + 1928 /*Model.RWV*/ + 2 * 4u) - pp_ld_f32(m2 + 1928 /*Model.RWV*/ + 2 * 4u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 36), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        if (beside)
            {
                pp_st_f32(_fp + 0 + 2 * 4u, (f32)0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 36 + 2 * 4u) * 2.0e3f);
                if (pp_ld_f32(pos + 2 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 2 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 2 * 4u, -4.0e3f);
                            }
                    }
                else
                    if (pp_ld_f32(pos + 2 * 4u) < 0.0f)
                        {
                            if (pp_ld_f32(_fp + 0 + 2 * 4u) < 4.0e3f)
                                {
                                    pp_st_f32(_fp + 0 + 2 * 4u, 4.0e3f);
                                }
                        }
            }
        if (behind)
            {
                pp_st_f32(_fp + 0 + 0 * 4u, (f32)0);
            }
        else
            {
                pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 36 + 0 * 4u) * 2.0e3f);
                if (pp_ld_f32(pos + 0 * 4u) > 0.0f)
                    {
                        if (pp_ld_f32(_fp + 0 + 0 * 4u) > -4.0e3f)
                            {
                                pp_st_f32(_fp + 0 + 0 * 4u, -4.0e3f);
                            }
                        if (beside)
                            {
                                pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 2 * 12u + 0 * 4u));
                                k = 20000;
                                ({ u32 _t9 = _fp + 12 + 0 * 4u; pp_st_f32(_t9, pp_ld_f32(_t9) * ((f32)k * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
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
                            if (beside)
                                {
                                    pp_st_f32(_fp + 12 + 0 * 4u, pp_ld_f32(pos + 0 * 4u) - pp_ld_f32(m2 + 244 /*Model.BODYR*/ + 1 * 12u + 0 * 4u));
                                    k = 20000;
                                    ({ u32 _t10 = _fp + 12 + 0 * 4u; pp_st_f32(_t10, pp_ld_f32(_t10) * ((f32)k * fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)))); });
                                    if (pp_ld_f32(_fp + 12 + 0 * 4u) > pp_ld_f32(_fp + 0 + 0 * 4u))
                                        {
                                            pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 12 + 0 * 4u));
                                        }
                                }
                        }
            }
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 36 + 1 * 4u) * 1.0e2f);
        mass = (pp_ld_f32(m1 + 1476 /*Model.mass*/) + pp_ld_f32(m2 + 1476 /*Model.mass*/)) * 0.5f;
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(m2 + 1952 /*Model.UV*/ + 0 * 12u));
        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 12), pp_ai(_fp + 48), pp_ai(m1 + 1952 /*Model.UV*/ + 0 * 12u));
        scale = pp_ld_f32(m2 + 1476 /*Model.mass*/) / mass;
        pp_st_f32(_fp + 48 + 0 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) * scale);
        pp_st_f32(_fp + 48 + 1 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) * scale);
        pp_st_f32(_fp + 48 + 2 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) * scale);
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 0 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u));
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 1 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u));
        pp_st_f32(m1 + 292 /*Model.CENTERFORCE*/ + 2 * 4u, pp_ld_f32(m1 + 292 /*Model.CENTERFORCE*/ + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u));
        flag = pp_ld_s8(m1 + 1996 /*Model.unk7CC*/) == 2 || pp_ld_s8(m2 + 1996 /*Model.unk7CC*/) == 2;
        if (pp_ld_s8(0x8017A634u) == 1 || (pp_ld_s8(0x8017A634u) == 2 && flag) || pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(_fp + 48)) > pp_ld_f32(m1 + 1596 /*Model.unk63C*/) * 0.5f)
            {
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(m1 + 1600 /*Model.unk640*/) == 0 && pp_ld_s8(c1 + 857 /*Car.unk359*/) != 2)
                    {
                        pp_st_s8(m1 + 1600 /*Model.unk640*/, 1);
                    }
            }
        scale = pp_ld_f32(m1 + 1476 /*Model.mass*/) / mass;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) * scale);
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) * scale);
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) * scale);
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 0 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 0 * 4u) + pp_ld_f32(_fp + 0 + 0 * 4u));
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 1 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 1 * 4u) + pp_ld_f32(_fp + 0 + 1 * 4u));
        pp_st_f32(m2 + 292 /*Model.CENTERFORCE*/ + 2 * 4u, pp_ld_f32(m2 + 292 /*Model.CENTERFORCE*/ + 2 * 4u) + pp_ld_f32(_fp + 0 + 2 * 4u));
        if (pp_ld_s8(0x8017A634u) == 1 || (pp_ld_s8(0x8017A634u) == 2 && flag) || pp_call_f(0x8008B3C8u, "i", "vec3_length", 1, pp_ai(_fp + 0)) > pp_ld_f32(m2 + 1596 /*Model.unk63C*/) * 0.5f)
            {
                if (pp_ld_s32(0x8014A110u) != 6 && pp_ld_s8(m2 + 1600 /*Model.unk640*/) == 0 && pp_ld_s8(c2 + 857 /*Car.unk359*/) != 2)
                    {
                        pp_st_s8(m2 + 1600 /*Model.unk640*/, 1);
                    }
            }
    }
}

PPRet pp_thunk_setFBCollisionForce(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_setFBCollisionForce(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_setFBCollisionForce = { "setFBCollisionForce", 0x800CE358u, "iiiii", 'v', 32, pp_thunk_setFBCollisionForce, 'g' };
