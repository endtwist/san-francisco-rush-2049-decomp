/*
 * circle_camera_around_car — camera view 5, orbits the car.
 *
 * Moves the camera on a circle of radius 15 around the car, using the cosine
 * and sine of an angle driven by a timer.
 *
 * ROM: 0x800E9E2C (732 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_circle_camera_around_car(u32 object, u32 carpos, u32 matrix);

/* circle_camera_around_car @ 0x800E9E2C */
void pp_circle_camera_around_car(u32 object, u32 carpos, u32 matrix)
{
    PP_FRAME(_fp, 16);
    {
        f32 ang;
        s32 slot = pp_ld_s8(object + 860 /*.slot*/);
        if (LD(g_finished, pp_ld_s8(object + 859 /*.car*/), controller) == 1 && LD(finish_cam, pp_ld_s8(object + 859 /*.car*/), circle_clock) + 1.0e1f < pp_ld_f32(0x801543CCu))
            {
                ST(finish_cam, pp_ld_s8(object + 859 /*.car*/), circle_clock, pp_ld_f32(0x801543CCu));
                ST(g_finished, pp_ld_s8(object + 859 /*.car*/), controller, 2);
            }
        if (LD(g_finished, pp_ld_s8(object + 859 /*.car*/), controller) == 2)
            ang = ((f32)pp_rem_u32(pp_f2i_u32(LD(finish_cam, pp_ld_s8(object + 859 /*.car*/), circle_clock) * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
        else
            ang = ((f32)pp_rem_u32(pp_f2i_u32(pp_ld_f32(0x801543CCu) * 1.0e3f), 6000) * (1.0f / (f32)6000)) * 6.2831855f;
        pp_st_f32(_fp + 0 + 0 * 4u, rom_cosf(ang) * 15.0f);
        pp_st_f32(_fp + 0 + 1 * 4u, 1.0e1f);
        pp_st_f32(_fp + 0 + 2 * 4u, rom_sinf(ang) * 15.0f);
        ST(rear_view_blend, slot, blend, 0.0f);
        cam_view_follow(object, carpos, matrix, _fp + 0);
    }
}

PPRet pp_thunk_circle_camera_around_car(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circle_camera_around_car(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_circle_camera_around_car = { "circle_camera_around_car", 0x800E9E2Cu, "iii", 'v', 32, pp_thunk_circle_camera_around_car, 'g' };
