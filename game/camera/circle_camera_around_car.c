/*
 * circle_camera_around_car — camera view 5, orbits the car.
 *
 * Moves the camera on a circle of radius 15 around the car, using the cosine
 * and sine of an angle driven by a timer.
 *
 * ROM: 0x800E9E2C (732 bytes)
 */
#include "pp_rt.h"

void pp_circle_camera_around_car(u32 object, u32 carpos, u32 matrix);

/* circle_camera_around_car @ 0x800E9E2C */
void pp_circle_camera_around_car(u32 object, u32 carpos, u32 matrix)
{
    PP_FRAME(_fp, 16);
    {
        f32 ang;
        s32 slot = pp_ld_s8(object + 860 /*.slot*/);
        if (pp_ld_s8(0x80110680u + (u32)pp_ld_s8(object + 859 /*.car*/) * 1u) == 1 && pp_ld_f32(0x80110668u + (u32)pp_ld_s8(object + 859 /*.car*/) * 4u) + 1.0e1f < pp_ld_f32(0x801543CCu))
            {
                pp_st_f32(0x80110668u + (u32)pp_ld_s8(object + 859 /*.car*/) * 4u, pp_ld_f32(0x801543CCu));
                pp_st_s8(0x80110680u + (u32)pp_ld_s8(object + 859 /*.car*/) * 1u, 2);
            }
        if (pp_ld_s8(0x80110680u + (u32)pp_ld_s8(object + 859 /*.car*/) * 1u) == 2)
            ang = ((f32)pp_rem_u32(pp_f2i_u32(pp_ld_f32(0x80110668u + (u32)pp_ld_s8(object + 859 /*.car*/) * 4u) * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
        else
            ang = ((f32)pp_rem_u32(pp_f2i_u32(pp_ld_f32(0x801543CCu) * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
        pp_st_f32(_fp + 0 + 0 * 4u, pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(ang)) * 15.0f);
        pp_st_f32(_fp + 0 + 1 * 4u, 1.0e1f);
        pp_st_f32(_fp + 0 + 2 * 4u, pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(ang)) * 15.0f);
        pp_st_f32(0x80152720u + (u32)slot * 4u, 0.0f);
        pp_call_v(0x800E8D50u, "iiii", "cam_view_follow", 4, pp_ai(object), pp_ai(carpos), pp_ai(matrix), pp_ai(_fp + 0));
    }
}

PPRet pp_thunk_circle_camera_around_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circle_camera_around_car(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_circle_camera_around_car = { "circle_camera_around_car", 0x800E9E2Cu, "iii", 'v', 32, pp_thunk_circle_camera_around_car, 'g' };
