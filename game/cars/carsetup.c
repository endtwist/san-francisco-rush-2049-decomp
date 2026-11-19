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
 * Native: the car is a Car; its parameter record Car.tires (a CarSpec of car_spec_table, chosen by the car type) and tuning record
 * Car.params (car_tunes[tune_type_B]) are typed pointers, the torque curve torque_curve; the tire records are the members tire0_* .. tire3_*
 * (car_tire.h); the four body corners and the other vector members are the car's named members (the port's labels differ: the model's
 * names are by offset). The six helper routines (mass scale, tire slip factor, antispin gain, tire description copy, tire constants and
 * steer constants) are ports reached through the registry with the addresses the address map gives the car and its tire records.
 *
 * ROM: 0x800D0BA0 (1124 bytes)
 */
#include <math.h>
#include <stddef.h>
#include "pp_rt.h"
#include "rom_calls.h"
#undef carsetup   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/car_tire.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

static f32 traction_type_factor_get(const Car *m);
void carsetup(Car *m);

/* traction_type_factor_get (ROM 0x800D0A1C): the table by the vehicle's traction type */
static f32 traction_type_factor_get(const Car *m)
{
    return arr_8011121C[NAT_IDX(m->traction_type, 5)];
}

/* carsetup @ 0x800D0BA0 */
void carsetup(Car *m)
{
    CarTireRef tire[4] = { car_tire_ref(m, 0), car_tire_ref(m, 1), car_tire_ref(m, 2), car_tire_ref(m, 3) };
    f32 *const brake_gain[4] = { &m->brakegain_0, &m->brakegain_1, &m->brakegain_2, &m->brakegain_3 };
    f32 *const compression[4] = { &m->suscomp_0, &m->suscomp_1_5D0, &m->suscomp_2, &m->suscomp_3 };
    f32 *const tire_velocity[4][3] = {
        { &m->TIREV_0_x, &m->TIREV_0_y_98, &m->TIREV_0_z }, { &m->TIREV_1_x_A0, &m->TIREV_1_y, &m->TIREV_1_z_A8 },
        { &m->TIREV_2_x, &m->TIREV_2_y, &m->TIREV_2_z }, { &m->TIREV_3_x, &m->TIREV_3_y, &m->TIREV_3_z } };
    f32 *const tire_force[3][3] = {
        { &m->TIREFORCE_1_x_70, &m->TIREFORCE_1_y, &m->TIREFORCE_1_z_78 }, { &m->TIREFORCE_2_x, &m->TIREFORCE_2_y_80, &m->TIREFORCE_2_z_84 },
        { &m->TIREFORCE_3_x_88, &m->TIREFORCE_3_y, &m->TIREFORCE_3_z_90 } };
    const CarSpec *car;
    const bounds_t *size;
    f32 mass_delta;
    f32 max_length;
    f32 resistance;
    s32 mode;
    s32 type;
    s32 i;

    if (m->kind == 2)
        mode = m->slot_7C6 + 1;
    else
        mode = 0;
    type = m->car_type;
    car = car_spec_table[NAT_IDX(type, 13)].spec;
    m->params = &car_tunes[NAT_IDX(m->tune_type_B, 3)];
    m->tires = (CarSpec *)car;
    m->unk_5b8 = car_param_vals.v[NAT_IDX(car_param_idx.v[NAT_IDX(mode * 13 + type, 68)], 3)];
    m->mass_scale = car_mass_scale_calc(nat_map_n64(m));
    mass_delta = mass_part_value[NAT_IDX(m->mass_type, 6)].value - k_car_mass.part_reference_spring;
    type = m->car_type;
    m->spring = car_type_spring_base[NAT_IDX(type, 14)].rate + mass_delta * 1.0e3f;
    m->crashthreshold = car_type_damping_base[NAT_IDX(type, 13)].rate + mass_delta * k_car_mass.damping_per_mass_delta;
    m->mass = m->mass_scale * force_scale;
    m->magicdif = (u8)(car_type_drive_flags[NAT_IDX(type, 124)].flags & 1);
    m->nothrusttorque = (u8)(car_type_drive_flags[type].flags & 2);
    m->torquecurve = &torque_curve;
    m->torque_scale = tire_slip_factor_get(nat_map_n64(m));
    resistance = antispin_gain_get(nat_map_n64(m));
    m->drag = resistance;
    m->rolling_resistance = traction_type_factor_get(m);
    m->wheelbase_5C8 = car->tire_positions[0] - car->tire_positions[6];
    size = &bounds[type];
    m->BODYR_0_x = m->BODYR_2_x = size->side;
    m->BODYR_1_x_100 = m->BODYR_3_x_118 = -size->side;
    m->BODYR_0_y_F8 = m->BODYR_1_y = size->height;
    m->BODYR_2_y_110 = m->BODYR_3_y = size->height;
    m->BODYR_0_z = m->BODYR_1_z_108 = size->front;
    m->BODYR_2_z = m->BODYR_3_z_120 = -size->rear;
    max_length = size->rear < size->front ? size->front : size->rear;
    m->colrad = sqrtf((max_length * max_length + size->side * size->side) + size->height * size->height);
    for (i = 0; i < 4; i++) {
        const TireDesc *desc = i == 0 ? car->tire_info_0 : i == 1 ? car->tire_info_1 : i == 2 ? car->tire_info_2 : car->tire_info_3;

        tire_desc_copy(nat_map_n64(desc), nat_map_n64(tire[i].tradius));
        if (i < 2)
            tire_constants(nat_map_n64(m), nat_map_n64(tire[i].tradius), -car->tire_positions[(i + 2) * 3]);
        else
            tire_constants(nat_map_n64(m), nat_map_n64(tire[i].tradius), car->tire_positions[(i - 2) * 3]);
        *tire[i].angvel = m->V_z_48 / *tire[i].tradius;
        *compression[i] = 0.0f;
        *tire_velocity[i][0] = 0.0f;
        *tire_velocity[i][1] = 0.0f;
        *tire_velocity[i][2] = 0.0f;
    }
    for (i = 0; i < 4; i++)
        *brake_gain[i] = (m->mass * *tire[i].cfmax) * car_type_brake_gain_scale[NAT_IDX(m->car_type, 13)].scale;
    m->dwinvmi = *tire[2].invmi / (f32)2;
    steer_constants(nat_map_n64(m));
    m->GRW_z = 0.0f;
    m->GRW_x = 0.0f;
    m->GRW_y = -m->mass;
    m->gear_730 = 0;
    m->commandgear = 0;
    m->state_3F8 = 0;
    m->idt_638_ = 0.0f;
    m->D_x_58 = 0.0f;
    m->D_y = 0.0f;
    m->D_z_60 = 0.0f;
    m->G_x_208 = 0.0f;
    m->G_y = 0.0f;
    m->G_z_210 = 0.0f;
    m->CENTERMOMENT_x = 0.0f;
    m->CENTERMOMENT_y = 0.0f;
    m->CENTERMOMENT_z = 0.0f;
    for (i = 0; i < 3; i++) {
        *tire_force[i][0] = 0.0f;
        *tire_force[i][1] = 0.0f;
        *tire_force[i][2] = 0.0f;
    }
    m->TIREFORCE_0_x = 0.0f;
    m->TIREFORCE_0_y_68 = 0.0f;
    m->TIREFORCE_0_z = 0.0f;
    m->brake_3D4 = 0.0f;
    m->engtorque = 0.0f;
    m->clutchtorque = 0.0f;
    m->clutchangvel = 0.0f;
    m->transratio = 0.0f;
    m->totalratio = 0.0f;
    m->dwtorque = 0.0f;
    m->efdwinvmi = 0.0f;
    m->dwangvel = 0.0f;
}

PPRet pp_thunk_carsetup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    carsetup((Car *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_carsetup = { "carsetup", 0x800D0BA0u, "i", 'v', 32, pp_thunk_carsetup, 'g' };
