/*
 * phys_phase_b — pipeline phase B: tire forces and aerodynamic drag.
 *
 * For each wheel it builds a contact frame (wheel_contact_frame_build, with the steer angle
 * for the front wheels and 0 for the rear) and then a tire force
 * (tire_force_calc) into the car's TIREFORCE vector of that wheel; the two front forces' z is scaled by
 * 1 - throttle when negative. "Poor traction" for the rear wheels is derived from the
 * road codes. If unk_648 (the surface the car pushes against) is set it calls surface_push_apply.
 * Wind (D_x, D_y) is applied only when all four road codes are 8 (airborne)
 * and the race record's in_tunnel flag is clear. The drag force D_z is
 * +-(drag_const + base + k*s*s) with s the forward speed (V_z) less a wind term,
 * negated for s > 0 (base and k depend on flag 0x10 of the car's flags), scaled by a per-car
 * gear table when the car's state_3F8 is set, and then added to by a road-code dependent
 * term with the slip torque_scale. All tables and constants come from the model;
 * 1, 10, 20, 30 and 80 are ROM immediates.
 *
 * ROM: 0x800E23A4 (1688 bytes)
 * Native: takes the car; the per-wheel records are runs of consecutive floats of it (TIREV, TIREFORCE, tire_uv, suscomp, torque, roadcode: checked
 * in pa_phase_a.c, tire_force_calc.c and below), the car type's parameters are the CarSpec at car->tires. tire_force_calc is the native function
 * (its registry call is replayed under the harness, with the original's operands: the tire record of wheel i is the address of its first member),
 * surface_push_apply is called directly; wheel_contact_frame_build is not native (pa_contact_impulse.c) and stays a registry call on the
 * addresses of the car's members.
 *
 * dc-direct: 0x800E1F80=physics/surface_push_apply.c
 */
#include <stddef.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_idx.h"
#include "native/nat_bounds.h"
#include "native/nat_stage.h"
#include "rom_calls.h"
#undef surface_push_apply     /* the converted function, called directly */

_Static_assert(offsetof(Car, TIREV_3_z) - offsetof(Car, TIREV_0_x) == 11 * sizeof(f32), "Car.TIREV is not 12 consecutive floats");
_Static_assert(offsetof(Car, TIREFORCE_3_z_90) - offsetof(Car, TIREFORCE_0_x) == 11 * sizeof(f32), "Car.TIREFORCE is not 12 consecutive floats");
_Static_assert(offsetof(Car, tire_uv_35) - offsetof(Car, tire_uv_0) == 35 * sizeof(f32), "Car.tire_uv is not 36 consecutive floats");
_Static_assert(offsetof(Car, torque_3) - offsetof(Car, torque_0) == 3 * sizeof(f32), "Car.torque is not four consecutive floats");
_Static_assert(offsetof(Car, suscomp_3) - offsetof(Car, suscomp_0) == 3 * sizeof(f32), "Car.suscomp is not four consecutive floats");
_Static_assert(offsetof(Car, roadcode_3_618) - offsetof(Car, roadcode_0_60C) == 3 * sizeof(s32), "Car.roadcode is not four consecutive words");
_Static_assert(offsetof(Car, UV_22_30C) - offsetof(Car, UV_00_2EC) == 8 * sizeof(f32), "Car.UV is not nine consecutive floats");

void surface_push_apply(Car *m);
void (tire_force_calc)(Car *m, const f32 *tirev, const f32 *tireuvs, s32 tire_index, f32 torque, f32 *forcevec, f32 suscomp, f32 otsuscomp,
                       f32 springrate, f32 arspringrate, f32 cdamping, f32 rdamping, s32 poortract);
void phys_phase_b(Car *car);

#define TIRE_COUNT 4
#define TIRE_RECORD_STRIDE 0x5C   /* bytes between the tire records of the car (tire0_tradius, tire1_tradius, ...) */
#define ROAD_AIR 8                /* road code of a wheel in the air */

/* the contact frame of wheel i: the car's velocity and angular velocity, the wheel's position on the car and the steer angle give the wheel
 * basis and the tire basis */
static void wheel_frame(Car *car, s32 i, f32 steer)
{
    const CarSpec *spec = car->tires;
    const u32 wheel = nat_idx(i, TIRE_COUNT);

    wheel_contact_frame_build(nat_map_n64(&car->V_x_40), nat_map_n64(&car->W_x), nat_map_n64(&spec->tire_pos_x[wheel]), steer,
                              nat_map_n64(&car->UV_00_2EC), nat_map_n64(&car->wheel_basis[9 * wheel]),
                              nat_map_n64(&(&car->tire_uv_0)[9 * wheel]), nat_map_n64(&(&car->TIREV_0_x)[3 * wheel]));
}

/* the force of wheel i, from its suspension compression and that of the wheel on the same axle (other) */
static void tire_force(Car *car, s32 i, s32 other, s32 poor)
{
    const CarSpec *spec = car->tires;
    const u32 wheel = nat_idx(i, TIRE_COUNT);
    const u32 mate = nat_idx(other, TIRE_COUNT);
    const f32 *torque = &car->torque_0;
    const f32 *suscomp = &car->suscomp_0;
    const f32 *tirev = &(&car->TIREV_0_x)[3 * wheel];
    const f32 *tire_uv = &(&car->tire_uv_0)[9 * wheel];
    f32 *force = &(&car->TIREFORCE_0_x)[3 * wheel];

    NAT_CALL(pp_call_v(0x800BCBB8u, "iiiififfffffif", "tire_force_calc", 14, pp_ai(nat_map_n64(car)), pp_ai(nat_map_n64(tirev)), pp_ai(nat_map_n64(tire_uv)),
                       pp_ai(nat_map_n64(car) + 0x430u + (u32)TIRE_RECORD_STRIDE * wheel), pp_af(torque[wheel]), pp_ai(nat_map_n64(force)), pp_af(suscomp[wheel]),
                       pp_af(suscomp[mate]), pp_af(spec->springrate[wheel]), pp_af(spec->arspringrate), pp_af(spec->cdamping[wheel]),
                       pp_af(spec->rdamping[wheel]), pp_ai((u32)poor), pp_af(1.0f)),
             (tire_force_calc)(car, tirev, tire_uv, (s32)wheel, torque[wheel], force, suscomp[wheel], suscomp[mate], spec->springrate[wheel],
                               spec->arspringrate, spec->cdamping[wheel], spec->rdamping[wheel], poor));
}

/* phys_phase_b @ 0x800E23A4 */
void phys_phase_b(Car *car)
{
    s32 *code = &car->roadcode_0_60C;
    f32 *tire_force_z0 = &car->TIREFORCE_0_z;
    f32 *tire_force_z1 = &car->TIREFORCE_1_z_78;
    const CarData *record;
    const CarSpec *spec;
    f32 throttle_left;
    f32 speed;
    f32 base;
    f32 k;
    s32 poor;

    wheel_frame(car, 0, car->steerangle);
    wheel_frame(car, 1, car->steerangle);
    wheel_frame(car, 2, 0.0f);
    wheel_frame(car, 3, 0.0f);
    tire_force(car, 0, 1, 0);
    tire_force(car, 1, 0, 0);
    throttle_left = 1.0f - car->throttle;
    if (*tire_force_z0 < 0.0f)
        *tire_force_z0 = *tire_force_z0 * throttle_left;
    if (*tire_force_z1 < 0.0f)
        *tire_force_z1 = *tire_force_z1 * throttle_left;
    poor = (code[2] == 1 || code[2] == 2) && (code[3] == 1 || code[0] == 2);
    tire_force(car, 2, 3, poor);
    tire_force(car, 3, 2, poor);
    if (car->unk_648)
        surface_push_apply(car);

    record = &NAT_AT(game_car, car->slot_7C6);
    if (!record->in_tunnel && code[0] == ROAD_AIR && code[1] == ROAD_AIR && code[2] == ROAD_AIR && code[3] == ROAD_AIR) {
        car->D_x_58 = car->UV_00_2EC * (f32)unk_80142726 * (f32)unk_80142726 * 80.0f;
        car->D_y = car->UV_10 * (f32)unk_80142726 * (f32)unk_80142726 * 80.0f;
    } else {
        car->D_x_58 = 0.0f;
        car->D_y = 0.0f;
    }
    if (!record->in_tunnel)
        speed = car->V_z_48 - car->UV_20_304 * (f32)unk_80142726 * 20.0f;
    else
        speed = car->V_z_48;
    spec = car->tires;
    if (car->flags & 0x10) {
        base = unk_801243CC;
        k = 10.0f;
    } else {
        base = 30.0f;
        k = spec->drag_quad;
    }
    if (speed > 0.0f)
        car->D_z_60 = -(spec->drag_const + base + k * speed * speed);
    else
        car->D_z_60 = spec->drag_const + base + k * speed * speed;
    if (car->state_3F8) {
        s32 row = car->kind == 2 ? car->slot_7C6 + 1 : 0;
        s8 index = car_param_idx.v[nat_idx((s32)((u32)row * 13u + car->car_type), sizeof car_param_idx.v)];

        car->D_z_60 = car->D_z_60 * NAT_AT(arr_8011416C, index);
    }
    if (code[3] == 1 && code[2] == 1)
        car->D_z_60 = car->D_z_60 + unk_80114160 * (unk_80142DB0 == 2 ? unk_801243D0 : 1.0f - car->torque_scale) * speed;
    else if (code[3] == 2 && code[2] == 2)
        car->D_z_60 = car->D_z_60 + unk_80114164 * (unk_80142DB0 == 2 ? unk_801243D4 : 1.0f - car->torque_scale) * speed;
    else
        car->D_z_60 = car->D_z_60 + unk_80114168 * (unk_80142DB0 == 2 ? 0.0f : car->torque_scale) * speed;
}

PPRet pp_thunk_phys_phase_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    phys_phase_b((Car *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_phys_phase_b = { "forces1", 0x800E23A4u, "i", 'v', 32, pp_thunk_phys_phase_b, 'h' };
