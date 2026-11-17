/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E23A4
 *   ROM addr : 0x800E23A4   size: 1688 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E23A4.c (byte-matched; lock src/blob/func_800E23A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/physics/func_800E23A4.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E23A4(u32 vehicle);

/* func_800E23A4 @ 0x800E23A4: mechanically ported by port.py */
void pp_func_800E23A4(u32 vehicle)
{
    {
        s32 poortract;
        f32 airfact;
        f32 speed;
        f32 drag_base;
        f32 drag_scale;
        airfact = 1.0f;
        poortract = 0;
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai(vehicle + 64 /*VehicleModel.velocity*/), pp_ai(vehicle + 76 /*VehicleModel.angular*/), pp_ai(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 28 * 4u), pp_af(pp_ld_f32(vehicle + 944 /*VehicleModel.steering*/)), pp_ai(vehicle + 748 /*VehicleModel.transform*/), pp_ai(vehicle + 784 /*VehicleModel.road_basis*/ + 0 * 36u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 0 * 36u), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 0 * 12u));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai(vehicle + 64 /*VehicleModel.velocity*/), pp_ai(vehicle + 76 /*VehicleModel.angular*/), pp_ai(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 31 * 4u), pp_af(pp_ld_f32(vehicle + 944 /*VehicleModel.steering*/)), pp_ai(vehicle + 748 /*VehicleModel.transform*/), pp_ai(vehicle + 784 /*VehicleModel.road_basis*/ + 1 * 36u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 1 * 36u), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 1 * 12u));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai(vehicle + 64 /*VehicleModel.velocity*/), pp_ai(vehicle + 76 /*VehicleModel.angular*/), pp_ai(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 34 * 4u), pp_af(0.0f), pp_ai(vehicle + 748 /*VehicleModel.transform*/), pp_ai(vehicle + 784 /*VehicleModel.road_basis*/ + 2 * 36u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 2 * 36u), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 2 * 12u));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai(vehicle + 64 /*VehicleModel.velocity*/), pp_ai(vehicle + 76 /*VehicleModel.angular*/), pp_ai(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 37 * 4u), pp_af(0.0f), pp_ai(vehicle + 748 /*VehicleModel.transform*/), pp_ai(vehicle + 784 /*VehicleModel.road_basis*/ + 3 * 36u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 3 * 36u), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 3 * 12u));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai(vehicle), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 0 * 12u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 0 * 36u), pp_ai(vehicle + 1072 /*VehicleModel.wheel_state*/ + 0 * 92u), pp_af(pp_ld_f32(vehicle + 948 /*VehicleModel.wheel_torque*/ + 0 * 4u)), pp_ai(vehicle + 100 /*VehicleModel.tire_force*/ + 0 * 12u), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 0 * 4u)), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 1 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 6 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 10 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 12 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 16 * 4u)), pp_ai((u32)poortract), pp_af(airfact));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai(vehicle), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 1 * 12u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 1 * 36u), pp_ai(vehicle + 1072 /*VehicleModel.wheel_state*/ + 1 * 92u), pp_af(pp_ld_f32(vehicle + 948 /*VehicleModel.wheel_torque*/ + 1 * 4u)), pp_ai(vehicle + 100 /*VehicleModel.tire_force*/ + 1 * 12u), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 1 * 4u)), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 0 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 7 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 10 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 13 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 17 * 4u)), pp_ai((u32)poortract), pp_af(airfact));
        {
            f32 tsc;
            tsc = (f32)1.0 - pp_ld_f32(vehicle + 976 /*VehicleModel.throttle*/);
            if (pp_ld_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 0 * 12u + 8 /*Vec3.z*/) < 0.0f)
                pp_st_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 0 * 12u + 8 /*Vec3.z*/, pp_ld_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 0 * 12u + 8 /*Vec3.z*/) * tsc);
            if (pp_ld_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 1 * 12u + 8 /*Vec3.z*/) < 0.0f)
                pp_st_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 1 * 12u + 8 /*Vec3.z*/, pp_ld_f32(vehicle + 100 /*VehicleModel.tire_force*/ + 1 * 12u + 8 /*Vec3.z*/) * tsc);
        }
        poortract = (pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 2 * 4u) == 1 || pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 2 * 4u) == 2) && (pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 3 * 4u) == 1 || pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 0 * 4u) == 2);
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai(vehicle), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 2 * 12u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 2 * 36u), pp_ai(vehicle + 1072 /*VehicleModel.wheel_state*/ + 2 * 92u), pp_af(pp_ld_f32(vehicle + 948 /*VehicleModel.wheel_torque*/ + 2 * 4u)), pp_ai(vehicle + 100 /*VehicleModel.tire_force*/ + 2 * 12u), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 2 * 4u)), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 3 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 8 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 10 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 14 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 18 * 4u)), pp_ai((u32)poortract), pp_af(airfact));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai(vehicle), pp_ai(vehicle + 148 /*VehicleModel.tire_velocity*/ + 3 * 12u), pp_ai(vehicle + 376 /*VehicleModel.tire_basis*/ + 3 * 36u), pp_ai(vehicle + 1072 /*VehicleModel.wheel_state*/ + 3 * 92u), pp_af(pp_ld_f32(vehicle + 948 /*VehicleModel.wheel_torque*/ + 3 * 4u)), pp_ai(vehicle + 100 /*VehicleModel.tire_force*/ + 3 * 12u), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 3 * 4u)), pp_af(pp_ld_f32(vehicle + 1484 /*VehicleModel.suspension*/ + 2 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 9 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 10 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 15 * 4u)), pp_af(pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 19 * 4u)), pp_ai((u32)poortract), pp_af(airfact));
        if (pp_ld_u32(vehicle + 1608 /*VehicleModel.direction*/))
            pp_call_v(0x800E1F80u, "i", "func_800E1F80", 1, pp_ai(vehicle));
        if (!pp_ld_s8(0x80152818u + (u32)pp_ld_s16(vehicle + 1990 /*VehicleModel.index*/) * 952u + 858 /*GameCar.disabled*/) && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 0 * 4u) == 8 && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 1 * 4u) == 8 && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 2 * 4u) == 8 && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 3 * 4u) == 8)
            {
                pp_st_f32(vehicle + 88 /*VehicleModel.wind_lateral*/, ((pp_ld_f32(vehicle + 748 /*VehicleModel.transform*/ + 0 /*Basis.rows*/ + 0 * 12u + 0 /*Vec3.x*/) * (f32)(s32)pp_ld_s8(0x80142726u)) * (f32)(s32)pp_ld_s8(0x80142726u)) * 8.0e1f);
                pp_st_f32(vehicle + 92 /*VehicleModel.wind_vertical*/, ((pp_ld_f32(vehicle + 748 /*VehicleModel.transform*/ + 0 /*Basis.rows*/ + 1 * 12u + 0 /*Vec3.x*/) * (f32)(s32)pp_ld_s8(0x80142726u)) * (f32)(s32)pp_ld_s8(0x80142726u)) * 8.0e1f);
            }
        else
            {
                pp_st_f32(vehicle + 88 /*VehicleModel.wind_lateral*/, 0.0f);
                pp_st_f32(vehicle + 92 /*VehicleModel.wind_vertical*/, 0.0f);
            }
        if (!pp_ld_s8(0x80152818u + (u32)pp_ld_s16(vehicle + 1990 /*VehicleModel.index*/) * 952u + 858 /*GameCar.disabled*/))
            speed = pp_ld_f32(vehicle + 64 /*VehicleModel.velocity*/ + 8 /*Vec3.z*/) - (pp_ld_f32(vehicle + 748 /*VehicleModel.transform*/ + 0 /*Basis.rows*/ + 2 * 12u + 0 /*Vec3.x*/) * (f32)(s32)pp_ld_s8(0x80142726u)) * 2.0e1f;
        else
            speed = pp_ld_f32(vehicle + 64 /*VehicleModel.velocity*/ + 8 /*Vec3.z*/);
        if (pp_ld_u32(vehicle + 2004 /*VehicleModel.flags*/) & 16)
            {
                drag_base = 5.0e3f;
                drag_scale = 1.0e1f;
            }
        else
            {
                drag_base = 3.0e1f;
                drag_scale = pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 22 * 4u);
            }
        if (speed > 0.0f)
            pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, -((pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 23 * 4u) + drag_base) + (drag_scale * speed) * speed));
        else
            pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, (pp_ld_f32(pp_ld_u32(vehicle + 0 /*VehicleModel.parameters*/) + 0 /*Parameters.values*/ + 23 * 4u) + drag_base) + (drag_scale * speed) * speed);
        if (pp_ld_s16(vehicle + 1016 /*VehicleModel.condition*/))
            {
                pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, pp_ld_f32(vehicle + 96 /*VehicleModel.drag*/) * pp_ld_f32(0x8011416Cu + (u32)pp_ld_s8(0x8011128Cu + (u32)(pp_ld_s8(vehicle + 1996 /*VehicleModel.mode*/) == 2 ? pp_ld_s16(vehicle + 1990 /*VehicleModel.index*/) + 1 : 0) * 13u + pp_ld_u8(vehicle + 8 * 1u) * 1u) * 4u));
            }
        if (pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 3 * 4u) == 1 && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 2 * 4u) == 1)
            {
                pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, pp_ld_f32(vehicle + 96 /*VehicleModel.drag*/) + (pp_ld_f32(0x80114160u) * (pp_ld_s8(0x80142DB0u) == 2 ? 0.1f : 1.0f - pp_ld_f32(vehicle + 1460 /*VehicleModel.slip*/))) * speed);
            }
        else
            if (pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 3 * 4u) == 2 && pp_ld_s32(vehicle + 1548 /*VehicleModel.wheel_mode*/ + 2 * 4u) == 2)
                {
                    pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, pp_ld_f32(vehicle + 96 /*VehicleModel.drag*/) + (pp_ld_f32(0x80114164u) * (pp_ld_s8(0x80142DB0u) == 2 ? 0.1f : 1.0f - pp_ld_f32(vehicle + 1460 /*VehicleModel.slip*/))) * speed);
                }
            else
                {
                    pp_st_f32(vehicle + 96 /*VehicleModel.drag*/, pp_ld_f32(vehicle + 96 /*VehicleModel.drag*/) + (pp_ld_f32(0x80114168u) * (pp_ld_s8(0x80142DB0u) == 2 ? (f32)0 : pp_ld_f32(vehicle + 1460 /*VehicleModel.slip*/))) * speed);
                }
    }
}

PPRet pp_thunk_func_800E23A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E23A4(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E23A4 = { "func_800E23A4", 0x800E23A4u, "i", 'v', 32, pp_thunk_func_800E23A4, 'g' };
