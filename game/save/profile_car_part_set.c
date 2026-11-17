/*
 * profile_car_part_set — stores one saved part option of a car.
 *
 * Arguments are a profile handle, a car index, an option number and a signed
 * value. If the stored byte at +1860 + car * 16 + option already equals the value
 * nothing happens. Otherwise the byte is written, the car's checksum word at
 * +1856 + car * 16 is recomputed over the 12 option bytes after it
 * (pak_block_checksum) and those 16 bytes are marked dirty in the profile's pak
 * note (pak_note_mark_dirty).
 *
 * ROM: 0x800C7578 (148 bytes)
 */
#include "pp_rt.h"

void pp_profile_car_part_set(u32 obj, u8 index, u8 field, s8 value);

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
