/*
 * profile_car_parts_default_set — sets one car's saved part options to defaults.
 *
 * Arguments are a profile and a car index. Calls profile_car_part_set for the car's 12 options. Options 0-9 come from the per-car
 * default tables (transmission, engine, tire, frame, parameter index, model type, tune index, variant index, texture index and the
 * ninth part's default); options 10 and 11 come from the front and rear wheel scale tables, converted as value * 100 - 75. A car
 * index outside the 13 cars is a fault.
 *
 * ROM: 0x800C760C (440 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"
void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value);

void pp_profile_car_parts_default_set(ProfileRef *p, s32 idx);

/* car_tex_index holds the texture index of a variant row, 13 bytes a row. The car model type of a car is at 136 + car of it and the default of the ninth car part at 68 + car. */
#define CAR_MODEL_TYPE_ROW 136
#define CAR_PART9_ROW 68

void pp_profile_car_parts_default_set(ProfileRef *p, s32 idx)
{
    (void)NAT_AT(car_tex_index, idx);    /* the 13 cars: every table below has one entry per car */
    pp_profile_car_part_set(p, (u8)idx, 0, NAT_AT(car_trans.defaults, idx));
    pp_profile_car_part_set(p, (u8)idx, 1, NAT_AT(car_engine.defaults, idx));
    pp_profile_car_part_set(p, (u8)idx, 2, NAT_AT(car_tire.defaults, idx));
    pp_profile_car_part_set(p, (u8)idx, 3, NAT_AT(car_frame.defaults, idx));
    pp_profile_car_part_set(p, (u8)idx, 4, NAT_AT(car_param_idx.v, idx));
    pp_profile_car_part_set(p, (u8)idx, 5, NAT_AT(car_tex_index, CAR_MODEL_TYPE_ROW + idx));
    pp_profile_car_part_set(p, (u8)idx, 6, NAT_AT(car_tune_idx, idx));
    pp_profile_car_part_set(p, (u8)idx, 7, NAT_AT(car_variant_idx, idx));
    pp_profile_car_part_set(p, (u8)idx, 8, NAT_AT(car_tex_index, idx));
    pp_profile_car_part_set(p, (u8)idx, 9, NAT_AT(car_tex_index, CAR_PART9_ROW + idx));
    pp_profile_car_part_set(p, (u8)idx, 10, pp_f2i_s8(NAT_AT(wheel_scale_front, idx) * 1.0e2f - 75.0f));
    pp_profile_car_part_set(p, (u8)idx, 11, pp_f2i_s8(NAT_AT(wheel_scale_rear, idx) * 1.0e2f - 75.0f));
}
