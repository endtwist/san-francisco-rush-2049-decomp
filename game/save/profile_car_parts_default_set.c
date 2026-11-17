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

void pp_profile_car_parts_default_set(u32 p, s32 idx);

void pp_profile_car_parts_default_set(u32 p, s32 idx)
{
    {
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(0), pp_ai((u32)pp_ld_s8(0x8011103Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(1), pp_ai((u32)pp_ld_s8(0x80111080u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(2), pp_ai((u32)pp_ld_s8(0x8011119Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(3), pp_ai((u32)pp_ld_s8(0x80111230u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(4), pp_ai((u32)pp_ld_s8(0x8011128Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(5), pp_ai((u32)pp_ld_s8(0x80111604u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(6), pp_ai((u32)pp_ld_s8(0x80111648u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(7), pp_ai((u32)pp_ld_s8(0x8011168Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(8), pp_ai((u32)pp_ld_s8(0x8011157Cu + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(9), pp_ai((u32)pp_ld_s8(0x801115C0u + (u32)idx * 1u)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(10), pp_ai((u32)pp_f2i_s8(pp_ld_f32(0x801112DCu + (u32)idx * 4u) * 1.0e2f - 75.0f)));
        pp_call_v(0x800C7578u, "iiii", "profile_car_part_set", 4, pp_ai(p), pp_ai((u8)idx), pp_ai(11), pp_ai((u32)pp_f2i_s8(pp_ld_f32(0x801113E0u + (u32)idx * 4u) * 1.0e2f - 75.0f)));
    }
}

PPRet pp_thunk_profile_car_parts_default_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_car_parts_default_set(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_parts_default_set = { "profile_car_parts_default_set", 0x800C760Cu, "ii", 'v', 32, pp_thunk_profile_car_parts_default_set, 'g' };
