/*
 * profile_init — builds a new default profile.
 *
 * Takes a profile handle. Clears the 44-byte object and the 2064-byte profile
 * data, sets byte +12 to 16, writes the default control config at +60 with its
 * checksum at +56 and copies it to the object (+33). It then sets the saved part
 * options of all 13 cars to their defaults, writes the 21 general options and,
 * for each of the 19 track indexes (the track index at 0x8014978C is stepped
 * through 0-18 and restored), the 20 per-track options from option_default_get.
 * Finally, for every mode value 0-6 it stores car 2 and view 2, and leaves the
 * mode byte at +71 at 0.
 * Includes a private copy of profile_car_parts_default_set (ROM 0x800C760C).
 *
 * ROM: 0x800CCCCC (400 bytes)
 */
#include "pp_rt.h"

static void pp_profile_car_parts_default_set(u32 p, s32 idx);
void pp_profile_init(u32 h);

static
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

void pp_profile_init(u32 h)
{
    {
        u32 data;
        s32 i;
        s8 saved;
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(pp_ld_u32(h)), pp_ai(0), pp_ai(44));
        data = pp_ld_u32(pp_ld_u32(pp_ld_u32(h) + 44 * 1u));
        pp_call_i(0x80002790u, "iii", "memset", 3, pp_ai(data), pp_ai(0), pp_ai(2064));
        pp_st_u8(data + 12 * 1u, 16);
        pp_call_v(0x800C77C4u, "i", "profile_controls_default", 1, pp_ai(data + 60 * 1u));
        pp_st_u8(data + 70 * 1u, 1);
        pp_st_s32(data + 56 * 1u, (s32)pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(data + 60 * 1u), pp_ai(11)));
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(pp_ld_u32(h) + 33 * 1u), pp_ai(data + 60 * 1u), pp_ai(11));
        for (i = 0; i < 13; i++)
            {
                pp_profile_car_parts_default_set(h, i);
            }
        for (i = 0; i < 21; i++)
            {
                pp_call_v(0x800B4818u, "iii", "profile_option_set", 3, pp_ai(h), pp_ai((u8)i), pp_ai((u32)(s8)pp_call_i(0x800CCB40u, "i", "option_default_get", 1, pp_ai((u32)i))));
            }
        saved = pp_ld_s8(0x8014978Cu);
        for (pp_st_s8(0x8014978Cu, 0); pp_ld_s8(0x8014978Cu) < 19; pp_st_s8(0x8014978Cu, (s8)(pp_ld_s8(0x8014978Cu) + 1)))
            {
                for (i = 21; i < 41; i++)
                    {
                        pp_call_v(0x800B4818u, "iii", "profile_option_set", 3, pp_ai(h), pp_ai((u8)i), pp_ai((u32)(s8)pp_call_i(0x800CCB40u, "i", "option_default_get", 1, pp_ai((u32)i))));
                    }
            }
        pp_st_s8(0x8014978Cu, saved);
        for (pp_st_u8(data + 71 * 1u, 0); pp_ld_u8(data + 71 * 1u) < 7; pp_st_u8(data + 71 * 1u, (u8)(pp_ld_u8(data + 71 * 1u) + 1)))
            {
                pp_call_v(0x800CCA04u, "ii", "profile_car_set", 2, pp_ai(h), pp_ai(2));
                pp_call_v(0x800CC8C8u, "ii", "profile_view_set", 2, pp_ai(h), pp_ai(2));
            }
        pp_st_u8(data + 71 * 1u, 0);
    }
}

PPRet pp_thunk_profile_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_profile_init = { "profile_init", 0x800CCCCCu, "i", 'v', 32, pp_thunk_profile_init, 'g' };
