/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E23A4
 *   ROM addr : 0x800E23A4   size: 1688 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E23A4.c (byte-matched; lock src/blob/func_800E23A4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E23A4.c (see docs/058). */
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
        (airfact = (f32)(0x1.0000000000000p+0f));
        (poortract = (s32)(0));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai((u32)((vehicle + 64 /*VehicleModel.velocity*/))), pp_ai((u32)((vehicle + 76 /*VehicleModel.angular*/))), pp_ai((u32)(((u32)(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(28) * 4u))))), pp_af(pp_ld_f32((vehicle + 944 /*VehicleModel.steering*/))), pp_ai((u32)((vehicle + 748 /*VehicleModel.transform*/))), pp_ai((u32)(((vehicle + 784 /*VehicleModel.road_basis*/) + (u32)(0) * 36u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(0) * 36u))), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(0) * 12u))));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai((u32)((vehicle + 64 /*VehicleModel.velocity*/))), pp_ai((u32)((vehicle + 76 /*VehicleModel.angular*/))), pp_ai((u32)(((u32)(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(31) * 4u))))), pp_af(pp_ld_f32((vehicle + 944 /*VehicleModel.steering*/))), pp_ai((u32)((vehicle + 748 /*VehicleModel.transform*/))), pp_ai((u32)(((vehicle + 784 /*VehicleModel.road_basis*/) + (u32)(1) * 36u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(1) * 36u))), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(1) * 12u))));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai((u32)((vehicle + 64 /*VehicleModel.velocity*/))), pp_ai((u32)((vehicle + 76 /*VehicleModel.angular*/))), pp_ai((u32)(((u32)(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(34) * 4u))))), pp_af(0x0.0p+0f), pp_ai((u32)((vehicle + 748 /*VehicleModel.transform*/))), pp_ai((u32)(((vehicle + 784 /*VehicleModel.road_basis*/) + (u32)(2) * 36u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(2) * 36u))), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(2) * 12u))));
        pp_call_v(0x800BCEE4u, "iiifiiii", "camera_collision_avoid", 8, pp_ai((u32)((vehicle + 64 /*VehicleModel.velocity*/))), pp_ai((u32)((vehicle + 76 /*VehicleModel.angular*/))), pp_ai((u32)(((u32)(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(37) * 4u))))), pp_af(0x0.0p+0f), pp_ai((u32)((vehicle + 748 /*VehicleModel.transform*/))), pp_ai((u32)(((vehicle + 784 /*VehicleModel.road_basis*/) + (u32)(3) * 36u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(3) * 36u))), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(3) * 12u))));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai((u32)(vehicle)), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(0) * 12u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(0) * 36u))), pp_ai((u32)(((u32)(((vehicle + 1072 /*VehicleModel.wheel_state*/) + (u32)(0) * 92u))))), pp_af(pp_ld_f32(((vehicle + 948 /*VehicleModel.wheel_torque*/) + (u32)(0) * 4u))), pp_ai((u32)(((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(0) * 12u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(0) * 4u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(1) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(6) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(10) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(12) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(16) * 4u))), pp_ai((u32)(poortract)), pp_af(airfact));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai((u32)(vehicle)), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(1) * 12u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(1) * 36u))), pp_ai((u32)(((u32)(((vehicle + 1072 /*VehicleModel.wheel_state*/) + (u32)(1) * 92u))))), pp_af(pp_ld_f32(((vehicle + 948 /*VehicleModel.wheel_torque*/) + (u32)(1) * 4u))), pp_ai((u32)(((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(1) * 12u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(1) * 4u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(0) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(7) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(10) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(13) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(17) * 4u))), pp_ai((u32)(poortract)), pp_af(airfact));
        {
            f32 tsc;
            (tsc = (f32)((((f32)(0x1.0000000000000p+0)) - pp_ld_f32((vehicle + 976 /*VehicleModel.throttle*/)))));
            if ((pp_ld_f32((((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(0) * 12u) + 8 /*Vec3.z*/)) < 0x0.0p+0f))
                ({ u32 _t1 = (((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(0) * 12u) + 8 /*Vec3.z*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(tsc))); });
            if ((pp_ld_f32((((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(1) * 12u) + 8 /*Vec3.z*/)) < 0x0.0p+0f))
                ({ u32 _t2 = (((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(1) * 12u) + 8 /*Vec3.z*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(tsc))); });
        }
        (poortract = (s32)((((((pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(2) * 4u)) == 1) || (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(2) * 4u)) == 2))) && (((pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(3) * 4u)) == 1) || (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(0) * 4u)) == 2)))))));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai((u32)(vehicle)), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(2) * 12u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(2) * 36u))), pp_ai((u32)(((u32)(((vehicle + 1072 /*VehicleModel.wheel_state*/) + (u32)(2) * 92u))))), pp_af(pp_ld_f32(((vehicle + 948 /*VehicleModel.wheel_torque*/) + (u32)(2) * 4u))), pp_ai((u32)(((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(2) * 12u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(2) * 4u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(3) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(8) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(10) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(14) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(18) * 4u))), pp_ai((u32)(poortract)), pp_af(airfact));
        pp_call_v(0x800BCBB8u, "iiiififfffffif", "camera_follow_target", 14, pp_ai((u32)(vehicle)), pp_ai((u32)(((vehicle + 148 /*VehicleModel.tire_velocity*/) + (u32)(3) * 12u))), pp_ai((u32)(((vehicle + 376 /*VehicleModel.tire_basis*/) + (u32)(3) * 36u))), pp_ai((u32)(((u32)(((vehicle + 1072 /*VehicleModel.wheel_state*/) + (u32)(3) * 92u))))), pp_af(pp_ld_f32(((vehicle + 948 /*VehicleModel.wheel_torque*/) + (u32)(3) * 4u))), pp_ai((u32)(((vehicle + 100 /*VehicleModel.tire_force*/) + (u32)(3) * 12u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(3) * 4u))), pp_af(pp_ld_f32(((vehicle + 1484 /*VehicleModel.suspension*/) + (u32)(2) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(9) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(10) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(15) * 4u))), pp_af(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(19) * 4u))), pp_ai((u32)(poortract)), pp_af(airfact));
        if (pp_ld_u32((vehicle + 1608 /*VehicleModel.direction*/)))
            pp_call_v(0x800E1F80u, "i", "func_800E1F80", 1, pp_ai((u32)(vehicle)));
        if ((((((!pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((vehicle + 1990 /*VehicleModel.index*/))) * 952u) + 858 /*GameCar.disabled*/))) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(0) * 4u)) == 8)) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(1) * 4u)) == 8)) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(2) * 4u)) == 8)) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(3) * 4u)) == 8)))
            {
                pp_st_f32((vehicle + 88 /*VehicleModel.wind_lateral*/), (((((pp_ld_f32(((((vehicle + 748 /*VehicleModel.transform*/) + 0 /*Basis.rows*/) + (u32)(0) * 12u) + 0 /*Vec3.x*/)) * ((f32)(((s32)(pp_ld_s8(0x80142726u))))))) * ((f32)(((s32)(pp_ld_s8(0x80142726u))))))) * 0x1.4000000000000p+6f));
                pp_st_f32((vehicle + 92 /*VehicleModel.wind_vertical*/), (((((pp_ld_f32(((((vehicle + 748 /*VehicleModel.transform*/) + 0 /*Basis.rows*/) + (u32)(1) * 12u) + 0 /*Vec3.x*/)) * ((f32)(((s32)(pp_ld_s8(0x80142726u))))))) * ((f32)(((s32)(pp_ld_s8(0x80142726u))))))) * 0x1.4000000000000p+6f));
            }
        else
            {
                pp_st_f32((vehicle + 88 /*VehicleModel.wind_lateral*/), 0x0.0p+0f);
                pp_st_f32((vehicle + 92 /*VehicleModel.wind_vertical*/), 0x0.0p+0f);
            }
        if ((!pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16((vehicle + 1990 /*VehicleModel.index*/))) * 952u) + 858 /*GameCar.disabled*/))))
            (speed = (f32)((pp_ld_f32(((vehicle + 64 /*VehicleModel.velocity*/) + 8 /*Vec3.z*/)) - (((pp_ld_f32(((((vehicle + 748 /*VehicleModel.transform*/) + 0 /*Basis.rows*/) + (u32)(2) * 12u) + 0 /*Vec3.x*/)) * ((f32)(((s32)(pp_ld_s8(0x80142726u))))))) * 0x1.4000000000000p+4f))));
        else
            (speed = (f32)(pp_ld_f32(((vehicle + 64 /*VehicleModel.velocity*/) + 8 /*Vec3.z*/))));
        if ((pp_ld_u32((vehicle + 2004 /*VehicleModel.flags*/)) & ((u32)(16))))
            {
                (drag_base = (f32)(0x1.3880000000000p+12f));
                (drag_scale = (f32)(0x1.4000000000000p+3f));
            }
        else
            {
                (drag_base = (f32)(0x1.e000000000000p+4f));
                (drag_scale = (f32)(pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(22) * 4u))));
            }
        if ((speed > 0x0.0p+0f))
            pp_st_f32((vehicle + 96 /*VehicleModel.drag*/), (-(((pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(23) * 4u)) + drag_base) + (((drag_scale * speed)) * speed)))));
        else
            pp_st_f32((vehicle + 96 /*VehicleModel.drag*/), ((pp_ld_f32(((pp_ld_u32((vehicle + 0 /*VehicleModel.parameters*/)) + 0 /*Parameters.values*/) + (u32)(23) * 4u)) + drag_base) + (((drag_scale * speed)) * speed)));
        if (pp_ld_s16((vehicle + 1016 /*VehicleModel.condition*/)))
            {
                ({ u32 _t3 = (vehicle + 96 /*VehicleModel.drag*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(pp_ld_f32((0x8011416Cu + (u32)(pp_ld_s8(((0x8011128Cu + (u32)(((((s32)(pp_ld_s8((vehicle + 1996 /*VehicleModel.mode*/)))) == 2) ? (((s32)(pp_ld_s16((vehicle + 1990 /*VehicleModel.index*/)))) + 1) : 0)) * 13u) + (u32)(pp_ld_u8(((((u32)(vehicle))) + (u32)(8) * 1u))) * 1u))) * 4u))))); });
            }
        if (((pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(3) * 4u)) == 1) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(2) * 4u)) == 1)))
            {
                ({ u32 _t4 = (vehicle + 96 /*VehicleModel.drag*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)((((pp_ld_f32(0x80114160u) * (((((s32)(pp_ld_s8(0x80142DB0u))) == 2) ? 0x1.99999a0000000p-4f : (0x1.0000000000000p+0f - pp_ld_f32((vehicle + 1460 /*VehicleModel.slip*/))))))) * speed)))); });
            }
        else
            if (((pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(3) * 4u)) == 2) && (pp_ld_s32(((vehicle + 1548 /*VehicleModel.wheel_mode*/) + (u32)(2) * 4u)) == 2)))
                {
                    ({ u32 _t5 = (vehicle + 96 /*VehicleModel.drag*/); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)((((pp_ld_f32(0x80114164u) * (((((s32)(pp_ld_s8(0x80142DB0u))) == 2) ? 0x1.99999a0000000p-4f : (0x1.0000000000000p+0f - pp_ld_f32((vehicle + 1460 /*VehicleModel.slip*/))))))) * speed)))); });
                }
            else
                {
                    ({ u32 _t6 = (vehicle + 96 /*VehicleModel.drag*/); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)((((pp_ld_f32(0x80114168u) * (((((s32)(pp_ld_s8(0x80142DB0u))) == 2) ? ((f32)(0)) : pp_ld_f32((vehicle + 1460 /*VehicleModel.slip*/)))))) * speed)))); });
                }
    }
}

PPRet pp_thunk_func_800E23A4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E23A4((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E23A4 = { "func_800E23A4", 0x800E23A4u, "i", 'v', 32, pp_thunk_func_800E23A4, 'g' };
