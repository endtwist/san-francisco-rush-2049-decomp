/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_number
 *   ROM addr : 0x800C760C   size: 440 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/draw_number/dn.c (byte-matched; lock src/blob/groups/draw_number/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/profile_records_rebuild.c (see docs/058). */
#include "pp_rt.h"

void pp_profile_records_rebuild(u32 p, s32 idx);

/* draw_number @ 0x800C760C: mechanically ported by port.py */
void pp_profile_records_rebuild(u32 p, s32 idx)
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

PPRet pp_thunk_profile_records_rebuild(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_records_rebuild(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_profile_records_rebuild = { "profile_records_rebuild", 0x800C760Cu, "ii", 'v', 32, pp_thunk_profile_records_rebuild, 'g' };
