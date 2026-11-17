/*
 * carsetup — sets up a car's physics record from its car type.
 *
 * Fills the vehicle record for the type at +8: car and tune pointers,
 * mass scale (car_mass_scale_calc), mass, spring and damping rates (from
 * the type tables and the mass part), drag, rolling resistance
 * (traction_type_factor_get, ROM 0x800D0A1C: table 0x8011121C by the
 * vehicle's traction type), torque curve, wheelbase, the four body
 * corners and collision radius from the type's size entry (0x8011F844,
 * 16 bytes). For each of the four tyres copies the tyre description
 * (ROM 0x800D09E8), computes the tyre constants (ROM 0x800D08E4) and clears
 * the compression and tyre velocity. Then sets the brake gains and
 * drive inertia, calls steer_constants (ROM 0x800D0894), sets gravity
 * to -mass along y and zeroes the dynamic state (gears, forces,
 * velocities, clutch, brake, engine torque).
 *
 * ROM: 0x800D0BA0 (1124 bytes)
 */
#include "pp_rt.h"

static f32 pp_traction_type_factor_get(u32 m);
void pp_carsetup(u32 m);

static
f32 pp_traction_type_factor_get(u32 m)
{
    {
        return pp_ld_f32(0x8011121Cu + (u32)pp_ld_s8(m + 13 /*Vehicle2056.traction_type*/) * 4u);
    }
}

void pp_carsetup(u32 m)
{
    {
        u32 car;
        u32 size;
        f32 mass_delta;
        f32 max_length;
        f32 resistance;
        s32 mode;
        s32 type;
        s32 i;
        if (pp_ld_s8(m + 1996 /*Vehicle2056.mode*/) == 2)
            mode = pp_ld_s16(m + 1990 /*Vehicle2056.active_index*/) + 1;
        else
            mode = 0;
        type = pp_ld_u8(m + 8 /*Vehicle2056.car_type*/);
        car = pp_ld_u32(0x80110D08u + (u32)type * 4u);
        pp_st_u32(m + 4 /*Vehicle2056.tune*/, 0x801116D0u + (u32)pp_ld_s8(m + 11 /*Vehicle2056.tune_type*/) * 44u);
        pp_st_u32(m + 0 /*Vehicle2056.car*/, car);
        pp_st_f32(m + 1464 /*Vehicle2056.parameter1464*/, pp_ld_f32(0x801112D0u + (u32)pp_ld_s8(0x8011128Cu + (u32)(mode * 13 + type) * 1u) * 4u));
        pp_st_f32(m + 1472 /*Vehicle2056.mass_scale*/, pp_call_f(0x800D0B14u, "i", "car_mass_scale_calc", 1, pp_ai(m)));
        mass_delta = pp_ld_f32(0x80111274u + (u32)pp_ld_s8(m + 14 /*Vehicle2056.mass_type*/) * 4u) - pp_ld_f32(0x80124158u);
        type = pp_ld_u8(m + 8 /*Vehicle2056.car_type*/);
        pp_st_f32(m + 1476 /*Vehicle2056.spring*/, pp_ld_f32(0x80110E0Cu + (u32)type * 4u) + mass_delta * 1.0e3f);
        pp_st_f32(m + 1596 /*Vehicle2056.damping*/, pp_ld_f32(0x80110E44u + (u32)type * 4u) + mass_delta * pp_ld_f32(0x8012415Cu));
        pp_st_f32(m + 1468 /*Vehicle2056.mass*/, pp_ld_f32(m + 1472 /*Vehicle2056.mass_scale*/) * pp_ld_f32(0x80142764u));
        pp_st_u8(m + 1448 /*Vehicle2056.flags*/ + 0 * 1u, (u8)(pp_ld_s8(0x801114E4u + (u32)type * 1u) & 1));
        pp_st_u8(m + 1448 /*Vehicle2056.flags*/ + 1 * 1u, (u8)(pp_ld_s8(0x801114E4u + (u32)type * 1u) & 2));
        pp_st_u32(m + 1036 /*Vehicle2056.torque_curve*/, 0x8011F724u);
        pp_st_f32(m + 1460 /*Vehicle2056.torque_scale*/, pp_call_f(0x800D0AA0u, "i", "tire_slip_factor_get", 1, pp_ai(m)));
        resistance = pp_call_f(0x800D0A34u, "i", "antispin_gain_get", 1, pp_ai(m));
        pp_st_f32(m + 1452 /*Vehicle2056.drag*/, resistance);
        pp_st_f32(m + 1456 /*Vehicle2056.rolling_resistance*/, pp_traction_type_factor_get(m));
        pp_st_f32(m + 1480 /*Vehicle2056.wheelbase*/, pp_ld_f32(car + 120 /*Car.tire_positions*/ + 0 * 12u + 0 /*Vec3.x*/) - pp_ld_f32(car + 120 /*Car.tire_positions*/ + 2 * 12u + 0 /*Vec3.x*/));
        size = 0x8011F844u + pp_ld_u8(m + 8 /*Vehicle2056.car_type*/) * 16u;
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 0 * 12u + 0 /*Vec3.x*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 2 * 12u + 0 /*Vec3.x*/, pp_ld_f32(size + 8 /*Collision16.side*/)));
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 1 * 12u + 0 /*Vec3.x*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 3 * 12u + 0 /*Vec3.x*/, -pp_ld_f32(size + 8 /*Collision16.side*/)));
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 0 * 12u + 4 /*Vec3.y*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 1 * 12u + 4 /*Vec3.y*/, pp_ld_f32(size + 12 /*Collision16.height*/)));
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 2 * 12u + 4 /*Vec3.y*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 3 * 12u + 4 /*Vec3.y*/, pp_ld_f32(size + 12 /*Collision16.height*/)));
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 0 * 12u + 8 /*Vec3.z*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 1 * 12u + 8 /*Vec3.z*/, pp_ld_f32(size + 0 /*Collision16.front*/)));
        pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 2 * 12u + 8 /*Vec3.z*/, pp_st_f32(m + 244 /*Vehicle2056.body_corner*/ + 3 * 12u + 8 /*Vec3.z*/, -pp_ld_f32(size + 4 /*Collision16.rear*/)));
        max_length = pp_ld_f32(size + 4 /*Collision16.rear*/) < pp_ld_f32(size + 0 /*Collision16.front*/) ? pp_ld_f32(size + 0 /*Collision16.front*/) : pp_ld_f32(size + 4 /*Collision16.rear*/);
        pp_st_f32(m + 1620 /*Vehicle2056.collision_radius*/, sqrtf((max_length * max_length + pp_ld_f32(size + 8 /*Collision16.side*/) * pp_ld_f32(size + 8 /*Collision16.side*/)) + pp_ld_f32(size + 12 /*Collision16.height*/) * pp_ld_f32(size + 12 /*Collision16.height*/)));
        for (i = 0; i < 4; i++)
            {
                pp_call_v(0x800D09E8u, "ii", "tire_desc_copy", 2, pp_ai(pp_ld_u32(car + 96 /*Car.tire_info*/ + (u32)i * 4u)), pp_ai(m + 1072 /*Vehicle2056.tires*/ + (u32)i * 92u));
                if (i < 2)
                    pp_call_v(0x800D08E4u, "iif", "tire_constants", 3, pp_ai(m), pp_ai(m + 1072 /*Vehicle2056.tires*/ + (u32)i * 92u), pp_af(-pp_ld_f32(car + 120 /*Car.tire_positions*/ + (u32)(i + 2) * 12u + 0 /*Vec3.x*/)));
                else
                    pp_call_v(0x800D08E4u, "iif", "tire_constants", 3, pp_ai(m), pp_ai(m + 1072 /*Vehicle2056.tires*/ + (u32)i * 92u), pp_af(pp_ld_f32(car + 120 /*Car.tire_positions*/ + (u32)(i - 2) * 12u + 0 /*Vec3.x*/)));
                pp_st_f32(m + 1072 /*Vehicle2056.tires*/ + (u32)i * 92u + 0 /*Tire92.values*/ + 18 * 4u, pp_ld_f32(m + 72 /*Vehicle2056.velocity*/) / pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + (u32)i * 92u + 0 /*Tire92.values*/ + 0 * 4u));
                pp_st_f32(m + 1484 /*Vehicle2056.compression*/ + (u32)i * 4u, 0.0f);
                pp_st_f32(m + 148 /*Vehicle2056.tire_velocity*/ + (u32)i * 12u + 0 /*Vec3.x*/, 0.0f);
                pp_st_f32(m + 148 /*Vehicle2056.tire_velocity*/ + (u32)i * 12u + 4 /*Vec3.y*/, 0.0f);
                pp_st_f32(m + 148 /*Vehicle2056.tire_velocity*/ + (u32)i * 12u + 8 /*Vec3.z*/, 0.0f);
            }
        pp_st_f32(m + 988 /*Vehicle2056.brake_gain*/ + 0 * 4u, (pp_ld_f32(m + 1468 /*Vehicle2056.mass*/) * pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + 0 * 92u + 0 /*Tire92.values*/ + 4 * 4u)) * pp_ld_f32(0x80110DA4u + pp_ld_u8(m + 8 /*Vehicle2056.car_type*/) * 4u));
        pp_st_f32(m + 988 /*Vehicle2056.brake_gain*/ + 1 * 4u, (pp_ld_f32(m + 1468 /*Vehicle2056.mass*/) * pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + 1 * 92u + 0 /*Tire92.values*/ + 4 * 4u)) * pp_ld_f32(0x80110DA4u + pp_ld_u8(m + 8 /*Vehicle2056.car_type*/) * 4u));
        pp_st_f32(m + 988 /*Vehicle2056.brake_gain*/ + 2 * 4u, (pp_ld_f32(m + 1468 /*Vehicle2056.mass*/) * pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + 2 * 92u + 0 /*Tire92.values*/ + 4 * 4u)) * pp_ld_f32(0x80110DA4u + pp_ld_u8(m + 8 /*Vehicle2056.car_type*/) * 4u));
        pp_st_f32(m + 988 /*Vehicle2056.brake_gain*/ + 3 * 4u, (pp_ld_f32(m + 1468 /*Vehicle2056.mass*/) * pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + 3 * 92u + 0 /*Tire92.values*/ + 4 * 4u)) * pp_ld_f32(0x80110DA4u + pp_ld_u8(m + 8 /*Vehicle2056.car_type*/) * 4u));
        pp_st_f32(m + 1044 /*Vehicle2056.drive_inertia*/, pp_ld_f32(m + 1072 /*Vehicle2056.tires*/ + 2 * 92u + 0 /*Tire92.values*/ + 5 * 4u) / (f32)2);
        pp_call_v(0x800D0894u, "i", "steer_constants", 1, pp_ai(m));
        pp_st_f32(m + 724 /*Vehicle2056.gravity*/ + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 724 /*Vehicle2056.gravity*/ + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 724 /*Vehicle2056.gravity*/ + 4 /*Vec3.y*/, -pp_ld_f32(m + 1468 /*Vehicle2056.mass*/));
        pp_st_u8(m + 1840 /*Vehicle2056.ignition*/, 0);
        pp_st_s16(m + 1014 /*Vehicle2056.gear*/ + 0 * 2u, 0);
        pp_st_s16(m + 1014 /*Vehicle2056.gear*/ + 1 * 2u, 0);
        pp_st_f32(m + 1592 /*Vehicle2056.inverse_dt*/, 0.0f);
        pp_st_f32(m + 88 /*Vehicle2056.time*/ + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 88 /*Vehicle2056.time*/ + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 88 /*Vehicle2056.time*/ + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 520 /*Vehicle2056.angular*/ + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 520 /*Vehicle2056.angular*/ + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 520 /*Vehicle2056.angular*/ + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 316 /*Vehicle2056.delta*/ + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 316 /*Vehicle2056.delta*/ + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 316 /*Vehicle2056.delta*/ + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 0 * 12u + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 0 * 12u + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 0 * 12u + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 1 * 12u + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 1 * 12u + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 1 * 12u + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 2 * 12u + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 2 * 12u + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 112 /*Vehicle2056.tire_force*/ + 2 * 12u + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 100 /*Vehicle2056.center_moment*/ + 0 /*Vec3.x*/, 0.0f);
        pp_st_f32(m + 100 /*Vehicle2056.center_moment*/ + 4 /*Vec3.y*/, 0.0f);
        pp_st_f32(m + 100 /*Vehicle2056.center_moment*/ + 8 /*Vec3.z*/, 0.0f);
        pp_st_f32(m + 980 /*Vehicle2056.brake*/, 0.0f);
        pp_st_f32(m + 1028 /*Vehicle2056.engine_torque*/, 0.0f);
        pp_st_f32(m + 1056 /*Vehicle2056.drive_values*/ + 0 * 4u, 0.0f);
        pp_st_f32(m + 1056 /*Vehicle2056.drive_values*/ + 1 * 4u, 0.0f);
        pp_st_f32(m + 1056 /*Vehicle2056.drive_values*/ + 2 * 4u, 0.0f);
        pp_st_f32(m + 1056 /*Vehicle2056.drive_values*/ + 3 * 4u, 0.0f);
        pp_st_f32(m + 1040 /*Vehicle2056.clutch*/, 0.0f);
        pp_st_f32(m + 1048 /*Vehicle2056.trans_ratio*/, 0.0f);
        pp_st_f32(m + 1052 /*Vehicle2056.total_ratio*/, 0.0f);
    }
}

PPRet pp_thunk_carsetup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_carsetup(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_carsetup = { "carsetup", 0x800D0BA0u, "i", 'v', 32, pp_thunk_carsetup, 'g' };
