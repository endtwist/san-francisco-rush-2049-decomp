/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : track_info_display
 *   ROM addr : 0x800D0BA0   size: 1124 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/codex_car_resistance_b114/group.c (byte-matched; lock src/blob/groups/codex_car_resistance_b114/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/track_info_display.c (see docs/058). */
#include "pp_rt.h"

static f32 pp_func_800D0A1C(u32 m);
void pp_track_info_display(u32 m);

static /* func_800D0A1C @ 0x800D0A1C: mechanically ported by port.py */
f32 pp_func_800D0A1C(u32 m)
{
    {
        return pp_ld_f32((0x8011121Cu + (u32)(pp_ld_s8((m + 13 /*Vehicle2056.traction_type*/))) * 4u));
    }
}

/* track_info_display @ 0x800D0BA0: mechanically ported by port.py */
void pp_track_info_display(u32 m)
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
        if ((((s32)(pp_ld_s8((m + 1996 /*Vehicle2056.mode*/)))) == 2))
            (mode = (s32)((((s32)(pp_ld_s16((m + 1990 /*Vehicle2056.active_index*/)))) + 1)));
        else
            (mode = (s32)(0));
        (type = (s32)(((s32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))))));
        (car = (u32)(pp_ld_u32((0x80110D08u + (u32)(type) * 4u))));
        pp_st_u32((m + 4 /*Vehicle2056.tune*/), (0x801116D0u + (u32)(pp_ld_s8((m + 11 /*Vehicle2056.tune_type*/))) * 44u));
        pp_st_u32((m + 0 /*Vehicle2056.car*/), car);
        pp_st_f32((m + 1464 /*Vehicle2056.parameter1464*/), pp_ld_f32((0x801112D0u + (u32)(pp_ld_s8((0x8011128Cu + (u32)(((mode * 13) + type)) * 1u))) * 4u)));
        pp_st_f32((m + 1472 /*Vehicle2056.mass_scale*/), pp_call_f(0x800D0B14u, "i", "func_800D0B14", 1, pp_ai((u32)(m))));
        (mass_delta = (f32)((pp_ld_f32((0x80111274u + (u32)(pp_ld_s8((m + 14 /*Vehicle2056.mass_type*/))) * 4u)) - pp_ld_f32(0x80124158u))));
        (type = (s32)(((s32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))))));
        pp_st_f32((m + 1476 /*Vehicle2056.spring*/), (pp_ld_f32((0x80110E0Cu + (u32)(type) * 4u)) + (mass_delta * 0x1.f400000000000p+9f)));
        pp_st_f32((m + 1596 /*Vehicle2056.damping*/), (pp_ld_f32((0x80110E44u + (u32)(type) * 4u)) + (mass_delta * pp_ld_f32(0x8012415Cu))));
        pp_st_f32((m + 1468 /*Vehicle2056.mass*/), (pp_ld_f32((m + 1472 /*Vehicle2056.mass_scale*/)) * pp_ld_f32(0x80142764u)));
        pp_st_u8(((m + 1448 /*Vehicle2056.flags*/) + (u32)(0) * 1u), ((u8)((((s32)(pp_ld_s8((0x801114E4u + (u32)(type) * 1u)))) & 1))));
        pp_st_u8(((m + 1448 /*Vehicle2056.flags*/) + (u32)(1) * 1u), ((u8)((((s32)(pp_ld_s8((0x801114E4u + (u32)(type) * 1u)))) & 2))));
        pp_st_u32((m + 1036 /*Vehicle2056.torque_curve*/), 0x8011F724u);
        pp_st_f32((m + 1460 /*Vehicle2056.torque_scale*/), pp_call_f(0x800D0AA0u, "i", "func_800D0AA0", 1, pp_ai((u32)(m))));
        (resistance = (f32)(pp_call_f(0x800D0A34u, "i", "func_800D0A34", 1, pp_ai((u32)(m)))));
        pp_st_f32((m + 1452 /*Vehicle2056.drag*/), resistance);
        pp_st_f32((m + 1456 /*Vehicle2056.rolling_resistance*/), pp_func_800D0A1C(m));
        pp_st_f32((m + 1480 /*Vehicle2056.wheelbase*/), (pp_ld_f32((((car + 120 /*Car.tire_positions*/) + (u32)(0) * 12u) + 0 /*Vec3.x*/)) - pp_ld_f32((((car + 120 /*Car.tire_positions*/) + (u32)(2) * 12u) + 0 /*Vec3.x*/))));
        (size = (u32)((0x8011F844u + (u32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))) * 16u)));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(0) * 12u) + 0 /*Vec3.x*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(2) * 12u) + 0 /*Vec3.x*/), pp_ld_f32((size + 8 /*Collision16.side*/))));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(1) * 12u) + 0 /*Vec3.x*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(3) * 12u) + 0 /*Vec3.x*/), (-pp_ld_f32((size + 8 /*Collision16.side*/)))));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(0) * 12u) + 4 /*Vec3.y*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(1) * 12u) + 4 /*Vec3.y*/), pp_ld_f32((size + 12 /*Collision16.height*/))));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(2) * 12u) + 4 /*Vec3.y*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(3) * 12u) + 4 /*Vec3.y*/), pp_ld_f32((size + 12 /*Collision16.height*/))));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(0) * 12u) + 8 /*Vec3.z*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(1) * 12u) + 8 /*Vec3.z*/), pp_ld_f32((size + 0 /*Collision16.front*/))));
        pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(2) * 12u) + 8 /*Vec3.z*/), pp_st_f32((((m + 244 /*Vehicle2056.body_corner*/) + (u32)(3) * 12u) + 8 /*Vec3.z*/), (-pp_ld_f32((size + 4 /*Collision16.rear*/)))));
        (max_length = (f32)((((pp_ld_f32((size + 4 /*Collision16.rear*/)) < pp_ld_f32((size + 0 /*Collision16.front*/)))) ? pp_ld_f32((size + 0 /*Collision16.front*/)) : pp_ld_f32((size + 4 /*Collision16.rear*/)))));
        pp_st_f32((m + 1620 /*Vehicle2056.collision_radius*/), sqrtf((((max_length * max_length) + (pp_ld_f32((size + 8 /*Collision16.side*/)) * pp_ld_f32((size + 8 /*Collision16.side*/)))) + (pp_ld_f32((size + 12 /*Collision16.height*/)) * pp_ld_f32((size + 12 /*Collision16.height*/))))));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_call_v(0x800D09E8u, "ii", "func_800D09E8", 2, pp_ai((u32)(pp_ld_u32(((car + 96 /*Car.tire_info*/) + (u32)(i) * 4u)))), pp_ai((u32)(((m + 1072 /*Vehicle2056.tires*/) + (u32)(i) * 92u))));
                if ((i < 2))
                    pp_call_v(0x800D08E4u, "iif", "track_preview_handler", 3, pp_ai((u32)(m)), pp_ai((u32)(((m + 1072 /*Vehicle2056.tires*/) + (u32)(i) * 92u))), pp_af((-pp_ld_f32((((car + 120 /*Car.tire_positions*/) + (u32)((i + 2)) * 12u) + 0 /*Vec3.x*/)))));
                else
                    pp_call_v(0x800D08E4u, "iif", "track_preview_handler", 3, pp_ai((u32)(m)), pp_ai((u32)(((m + 1072 /*Vehicle2056.tires*/) + (u32)(i) * 92u))), pp_af(pp_ld_f32((((car + 120 /*Car.tire_positions*/) + (u32)((i - 2)) * 12u) + 0 /*Vec3.x*/))));
                pp_st_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(i) * 92u) + 0 /*Tire92.values*/) + (u32)(18) * 4u), (pp_ld_f32((m + 72 /*Vehicle2056.velocity*/)) / pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(i) * 92u) + 0 /*Tire92.values*/) + (u32)(0) * 4u))));
                pp_st_f32(((m + 1484 /*Vehicle2056.compression*/) + (u32)(i) * 4u), 0x0.0p+0f);
                pp_st_f32((((m + 148 /*Vehicle2056.tire_velocity*/) + (u32)(i) * 12u) + 0 /*Vec3.x*/), 0x0.0p+0f);
                pp_st_f32((((m + 148 /*Vehicle2056.tire_velocity*/) + (u32)(i) * 12u) + 4 /*Vec3.y*/), 0x0.0p+0f);
                pp_st_f32((((m + 148 /*Vehicle2056.tire_velocity*/) + (u32)(i) * 12u) + 8 /*Vec3.z*/), 0x0.0p+0f);
            }
        pp_st_f32(((m + 988 /*Vehicle2056.brake_gain*/) + (u32)(0) * 4u), ((pp_ld_f32((m + 1468 /*Vehicle2056.mass*/)) * pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(0) * 92u) + 0 /*Tire92.values*/) + (u32)(4) * 4u))) * pp_ld_f32((0x80110DA4u + (u32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))) * 4u))));
        pp_st_f32(((m + 988 /*Vehicle2056.brake_gain*/) + (u32)(1) * 4u), ((pp_ld_f32((m + 1468 /*Vehicle2056.mass*/)) * pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(1) * 92u) + 0 /*Tire92.values*/) + (u32)(4) * 4u))) * pp_ld_f32((0x80110DA4u + (u32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))) * 4u))));
        pp_st_f32(((m + 988 /*Vehicle2056.brake_gain*/) + (u32)(2) * 4u), ((pp_ld_f32((m + 1468 /*Vehicle2056.mass*/)) * pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(2) * 92u) + 0 /*Tire92.values*/) + (u32)(4) * 4u))) * pp_ld_f32((0x80110DA4u + (u32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))) * 4u))));
        pp_st_f32(((m + 988 /*Vehicle2056.brake_gain*/) + (u32)(3) * 4u), ((pp_ld_f32((m + 1468 /*Vehicle2056.mass*/)) * pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(3) * 92u) + 0 /*Tire92.values*/) + (u32)(4) * 4u))) * pp_ld_f32((0x80110DA4u + (u32)(pp_ld_u8((m + 8 /*Vehicle2056.car_type*/))) * 4u))));
        pp_st_f32((m + 1044 /*Vehicle2056.drive_inertia*/), (pp_ld_f32(((((m + 1072 /*Vehicle2056.tires*/) + (u32)(2) * 92u) + 0 /*Tire92.values*/) + (u32)(5) * 4u)) / ((f32)(2))));
        pp_call_v(0x800D0894u, "i", "func_800D0894", 1, pp_ai((u32)(m)));
        pp_st_f32(((m + 724 /*Vehicle2056.gravity*/) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32(((m + 724 /*Vehicle2056.gravity*/) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32(((m + 724 /*Vehicle2056.gravity*/) + 4 /*Vec3.y*/), (-pp_ld_f32((m + 1468 /*Vehicle2056.mass*/))));
        pp_st_u8((m + 1840 /*Vehicle2056.ignition*/), ((u8)(0)));
        pp_st_s16(((m + 1014 /*Vehicle2056.gear*/) + (u32)(0) * 2u), ((s16)(0)));
        pp_st_s16(((m + 1014 /*Vehicle2056.gear*/) + (u32)(1) * 2u), ((s16)(0)));
        pp_st_f32((m + 1592 /*Vehicle2056.inverse_dt*/), 0x0.0p+0f);
        pp_st_f32(((m + 88 /*Vehicle2056.time*/) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32(((m + 88 /*Vehicle2056.time*/) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32(((m + 88 /*Vehicle2056.time*/) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32(((m + 520 /*Vehicle2056.angular*/) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32(((m + 520 /*Vehicle2056.angular*/) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32(((m + 520 /*Vehicle2056.angular*/) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32(((m + 316 /*Vehicle2056.delta*/) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32(((m + 316 /*Vehicle2056.delta*/) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32(((m + 316 /*Vehicle2056.delta*/) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(0) * 12u) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(0) * 12u) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(0) * 12u) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(1) * 12u) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(1) * 12u) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(1) * 12u) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(2) * 12u) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(2) * 12u) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32((((m + 112 /*Vehicle2056.tire_force*/) + (u32)(2) * 12u) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32(((m + 100 /*Vehicle2056.center_moment*/) + 0 /*Vec3.x*/), 0x0.0p+0f);
        pp_st_f32(((m + 100 /*Vehicle2056.center_moment*/) + 4 /*Vec3.y*/), 0x0.0p+0f);
        pp_st_f32(((m + 100 /*Vehicle2056.center_moment*/) + 8 /*Vec3.z*/), 0x0.0p+0f);
        pp_st_f32((m + 980 /*Vehicle2056.brake*/), 0x0.0p+0f);
        pp_st_f32((m + 1028 /*Vehicle2056.engine_torque*/), 0x0.0p+0f);
        pp_st_f32(((m + 1056 /*Vehicle2056.drive_values*/) + (u32)(0) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + 1056 /*Vehicle2056.drive_values*/) + (u32)(1) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + 1056 /*Vehicle2056.drive_values*/) + (u32)(2) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + 1056 /*Vehicle2056.drive_values*/) + (u32)(3) * 4u), 0x0.0p+0f);
        pp_st_f32((m + 1040 /*Vehicle2056.clutch*/), 0x0.0p+0f);
        pp_st_f32((m + 1048 /*Vehicle2056.trans_ratio*/), 0x0.0p+0f);
        pp_st_f32((m + 1052 /*Vehicle2056.total_ratio*/), 0x0.0p+0f);
    }
}

PPRet pp_thunk_track_info_display(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_track_info_display((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_track_info_display = { "track_info_display", 0x800D0BA0u, "i", 'v', 32, pp_thunk_track_info_display, 'g' };
