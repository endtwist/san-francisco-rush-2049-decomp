/*
 * ai_moving_body_slow_factor — lowers a factor when objects lie in front of a car.
 *
 * For each 64-byte object of the table at *0x80150F38 (count in 0x80150F80, minus
 * the last) it takes the vector from the car position to the object, rotates it
 * into the car frame, and skips it unless it is ahead (z between 0 and 225) and
 * within 14 sideways. A z under 125 gives 0.75, up to 225 a value rising from
 * 0.75 to 1.0 (z-dependent), and the smallest value is stored in *out.
 *
 * ROM: 0x800BEE2C (496 bytes)
 */
#include "pp_rt.h"

void pp_ai_moving_body_slow_factor(u32 car, u32 out);

/* ai_moving_body_slow_factor @ 0x800BEE2C */
void pp_ai_moving_body_slow_factor(u32 car, u32 out)
{
    PP_FRAME(_fp, 24);
    {
        u32 p;
        f32 val;
        if (pp_ld_s32(0x80150F80u) != 0)
            {
                for (p = pp_ld_u32(0x80150F38u); p < pp_ld_u32(0x80150F38u) + (u32)(pp_ld_s32(0x80150F80u) - 1) * 64u; ({ u32 _o = p; p += 64u; _o; }))
                    {
                        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(p + 40 /*.unk28*/ + 0 * 4u) - pp_ld_f32(car + 1940 /*.unk794*/ + 0 * 4u));
                        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(p + 40 /*.unk28*/ + 1 * 4u) - pp_ld_f32(car + 1940 /*.unk794*/ + 1 * 4u));
                        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(p + 40 /*.unk28*/ + 2 * 4u) - pp_ld_f32(car + 1940 /*.unk794*/ + 2 * 4u));
                        pp_call_v(0x800A61B0u, "iii", "mat3_mul_vec3", 3, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_ai(car + 1952 /*.unk7A0*/ + 0 * 12u));
                        if (pp_ld_f32(_fp + 12 + 2 * 4u) < 0.0f)
                            {
                                continue;
                            }
                        if (pp_ld_f32(_fp + 12 + 2 * 4u) > 225.0f)
                            {
                                continue;
                            }
                        if (fabsf(pp_ld_f32(_fp + 12 + 0 * 4u)) > 14.0f)
                            {
                                continue;
                            }
                        if (pp_ld_f32(_fp + 12 + 2 * 4u) < 125.0f)
                            {
                                val = 0.75f;
                            }
                        else
                            if (pp_ld_f32(_fp + 12 + 2 * 4u) < 225.0f)
                                {
                                    val = 1.0f - (225.0f - pp_ld_f32(_fp + 12 + 2 * 4u)) * 0.0025f;
                                }
                            else
                                {
                                    val = (f32)1;
                                }
                        if (val < pp_ld_f32(out))
                            {
                                pp_st_f32(out, val);
                            }
                    }
            }
    }
}

PPRet pp_thunk_ai_moving_body_slow_factor(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_ai_moving_body_slow_factor(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_ai_moving_body_slow_factor = { "ai_moving_body_slow_factor", 0x800BEE2Cu, "ii", 'v', 32, pp_thunk_ai_moving_body_slow_factor, 'g' };
