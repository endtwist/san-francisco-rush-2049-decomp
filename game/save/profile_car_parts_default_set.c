/*
 * profile_car_parts_default_set — sets one car's saved part options to defaults.
 *
 * Arguments are a profile and a car index. Calls profile_car_part_set for the
 * car's 12 option numbers 0-11. Options 0-9 come from default tables indexed by
 * car (bytes at 0x8011103C, 0x80111080, 0x8011119C, 0x80111230, 0x8011128C,
 * 0x80111604, 0x80111648, 0x8011168C, 0x8011157C, 0x801115C0); options 10 and 11
 * come from two float tables (0x801112DC, 0x801113E0) converted as value * 100 - 75.
 *
 * ROM: 0x800C760C (440 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_profile_car_parts_default_set(u32 p, s32 idx);

void pp_profile_car_parts_default_set(u32 p, s32 idx)
{
    {
        profile_car_part_set(p, (u8)idx, 0, pp_ld_s8(0x8011103Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 1, pp_ld_s8(0x80111080u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 2, pp_ld_s8(0x8011119Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 3, pp_ld_s8(0x80111230u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 4, pp_ld_s8(0x8011128Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 5, LD(car_model_type, idx, type));
        profile_car_part_set(p, (u8)idx, 6, pp_ld_s8(0x80111648u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 7, pp_ld_s8(0x8011168Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 8, pp_ld_s8(0x8011157Cu + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 9, pp_ld_s8(0x801115C0u + (u32)idx * 1u));
        profile_car_part_set(p, (u8)idx, 10, pp_f2i_s8(pp_ld_f32(0x801112DCu + (u32)idx * 4u) * 1.0e2f - 75.0f));
        profile_car_part_set(p, (u8)idx, 11, pp_f2i_s8(pp_ld_f32(0x801113E0u + (u32)idx * 4u) * 1.0e2f - 75.0f));
    }
}

PPRet pp_thunk_profile_car_parts_default_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_car_parts_default_set(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_parts_default_set = { "profile_car_parts_default_set", 0x800C760Cu, "ii", 'v', 32, pp_thunk_profile_car_parts_default_set, 'g' };
