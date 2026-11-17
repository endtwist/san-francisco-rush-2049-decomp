/* wave-2 port (tools/port2/world/gen.py; transform port.py 1.1 (d2313233b2)).
 *   function : profile_car_part_set   ROM addr : 0x800C7578   size: 148 bytes
 *   source   : cloud/work/ipa-groups/codex_checksum_a17/group.c (NOT byte-matched; accepted on ROM-vs-C oracle identity)
 * Hand fixes go in game/save/profile_car_part_set.c. */
#include "pp_rt.h"

void pp_profile_car_part_set(u32 obj, u8 index, u8 field, s8 value);

/* profile_car_part_set @ 0x800C7578: mechanically ported by port.py */
void pp_profile_car_part_set(u32 obj, u8 index, u8 field, s8 value)
{
    {
        u32 base = pp_ld_u32(pp_ld_u32(pp_ld_u32(obj + 0 * 1u) + 44 * 1u) + 0 * 1u);
        if ((s8)pp_ld_u8(base + (u32)(index * 16 + field + 1860) * 1u) != value)
            {
                pp_st_u8(base + (u32)(index * 16 + field + 1860) * 1u, (u8)value);
                pp_st_u32(base + (u32)(index * 16) * 1u + 1856 * 1u, pp_call_i(0x800B466Cu, "ii", "pak_block_checksum", 2, pp_ai(base + (u32)(index * 16) * 1u + 1860 * 1u), pp_ai(12)));
                pp_call_v(0x800A2504u, "iii", "pak_note_mark_dirty", 3, pp_ai(pp_ld_u32(pp_ld_u32(obj + 0 * 1u) + 8 * 1u)), pp_ai(base + (u32)(index * 16) * 1u + 1856 * 1u), pp_ai(16));
            }
    }
}

PPRet pp_thunk_profile_car_part_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_profile_car_part_set(a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i, (s8)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_profile_car_part_set = { "profile_car_part_set", 0x800C7578u, "iiii", 'v', 32, pp_thunk_profile_car_part_set, 'g' };
