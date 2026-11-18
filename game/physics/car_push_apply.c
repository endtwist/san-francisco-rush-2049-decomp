/*
 * car_push_apply — shoves a car along a direction.
 *
 * The magnitude is one constant when the car's flag at +0x640 is 0 and
 * another otherwise. The direction is normalised and scaled by it (a
 * fixed vector along x when its squared length is below a constant),
 * rotated into the car's frame with the basis at +0x7A0 and added to the
 * car's force at +0x124.
 *
 * ROM: 0x800FD8DC (284 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_car_push_apply(u32 car, u32 dir);


void pp_car_push_apply(u32 car, u32 dir)
{
    PP_FRAME(_fp, 24);
    {
        f32 mag;
        f32 len;
        s32 i;
        if (pp_ld_s8(car + 1600 /*.unk640*/) == 0)
            {
                mag = LD(k_car_push.magnitude_normal);
            }
        else
            {
                mag = LD(k_car_push.magnitude_crashed);
            }
        len = (pp_ld_f32(dir + 0 * 4u) * pp_ld_f32(dir + 0 * 4u) + pp_ld_f32(dir + 1 * 4u) * pp_ld_f32(dir + 1 * 4u)) + pp_ld_f32(dir + 2 * 4u) * pp_ld_f32(dir + 2 * 4u);
        if (len < LD(k_car_push.min_len2))
            {
                pp_st_f32(_fp + 0 + 0 * 4u, mag);
                pp_st_f32(_fp + 0 + 1 * 4u, 0.0f);
                pp_st_f32(_fp + 0 + 2 * 4u, 0.0f);
            }
        else
            {
                len = mag / sqrtf(len);
                for (i = 0; i < 3; i++)
                    {
                        pp_st_f32(_fp + 0 + (u32)i * 4u, pp_ld_f32(dir + (u32)i * 4u) * len);
                    }
            }
        mat3_mul_vec3(_fp + 0, _fp + 12, car + 1952 /*.unk7A0*/ + 0 * 12u);
        pp_st_f32(car + 292 /*.unk124*/ + 0 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 0 * 4u) + pp_ld_f32(_fp + 12 + 0 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 1 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 1 * 4u) + pp_ld_f32(_fp + 12 + 1 * 4u));
        pp_st_f32(car + 292 /*.unk124*/ + 2 * 4u, pp_ld_f32(car + 292 /*.unk124*/ + 2 * 4u) + pp_ld_f32(_fp + 12 + 2 * 4u));
    }
}

PPRet pp_thunk_car_push_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_car_push_apply(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_car_push_apply = { "car_push_apply", 0x800FD8DCu, "ii", 'v', 32, pp_thunk_car_push_apply, 'g' };
