/*
 * profile_car_parts_default_set — sets one car's saved part options to defaults.
 *
 * Arguments are a profile and a car index. Calls profile_car_part_set for the
 * car's 12 option numbers 0-11. Options 0-9 come from default tables indexed by
 * car (bytes at 0x8011103C, 0x80111080, 0x8011119C, 0x80111230, 0x8011128C,
 * 0x80111604, 0x80111648, 0x8011168C, 0x8011157C, 0x801115C0); options 10 and 11
 * come from two float tables (0x801112DC, 0x801113E0) converted as value * 100 - 75.
 *
 * Native: the profile is a ProfileRef; the ten byte tables and the two float tables are the model's own arrays (car_trans.defaults,
 * car_engine.defaults, car_tire.defaults, car_frame.defaults, car_param_idx.v, arr_80111648, arr_8011168C,
 * and car_tex_index for the three byte tables it overlaps (arr_8011157C, car_model_type, car_part9), wheel_scale_front, wheel_scale_rear); a car index outside the 13 cars is a fault (the original read the
 * bytes after the table). profile_car_part_set stays a registry call with the N64 address of the profile (a native function, converted in
 * the same task, that the harness checks by its arguments).
 *
 * ROM: 0x800C760C (440 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#undef profile_car_part_set
void pp_profile_car_part_set(ProfileRef *obj, u8 index, u8 field, s8 value);

void pp_profile_car_parts_default_set(ProfileRef *p, s32 idx);

/* The byte tables at 0x8011157C are one table, car_tex_index (round 3, U3: the texture index of a variant row, 13 bytes a row, up to 14 rows). The
 * car model type of a car (the former car_model_type, 13 bytes from 0x80111604) is the bytes 136 + car of it, the first table (arr_8011157C) its row 0. */
#define CAR_MODEL_TYPE_ROW 136
/* the default of the ninth car part (the former car_part9.defaults, 13 bytes from 0x801115C0) */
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
    pp_profile_car_part_set(p, (u8)idx, 6, NAT_AT(arr_80111648, idx));
    pp_profile_car_part_set(p, (u8)idx, 7, NAT_AT(arr_8011168C, idx));
    pp_profile_car_part_set(p, (u8)idx, 8, NAT_AT(car_tex_index, idx));
    pp_profile_car_part_set(p, (u8)idx, 9, NAT_AT(car_tex_index, CAR_PART9_ROW + idx));
    pp_profile_car_part_set(p, (u8)idx, 10, pp_f2i_s8(NAT_AT(wheel_scale_front, idx) * 1.0e2f - 75.0f));
    pp_profile_car_part_set(p, (u8)idx, 11, pp_f2i_s8(NAT_AT(wheel_scale_rear, idx) * 1.0e2f - 75.0f));
}

PPRet pp_thunk_profile_car_parts_default_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_profile_car_parts_default_set((ProfileRef *)nat_obj_at(NAT_SID_ProfileRef, a[0].v.i), (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_parts_default_set = { "profile_car_parts_default_set", 0x800C760Cu, "ii", 'v', 32, pp_thunk_profile_car_parts_default_set, 'g' };
