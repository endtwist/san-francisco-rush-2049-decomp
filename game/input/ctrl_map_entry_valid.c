/*
 * ctrl_map_entry_valid — tests whether the control-binding slot under a player's cursor may be changed.
 *
 * car is the player index. The slot is entry idx = 0x8014A0F8[car] of that player's ten-byte binding row
 * (0x8013C068 + 10 * selector). It is valid when the entry is not 23, the entry's kind has the "assignable"
 * mark in the byte table at 0x80114060, slot 2 (idx == 2) holds 25 or 19 (stick kinds), and slots from 3 up
 * are not set to 19 or 25 (stick kinds are only allowed on the first three slots). Returns 1 or 0.
 *
 * ROM: 0x800D8078 (220 bytes)
 */
#include "pp_rt.h"

s32 pp_ctrl_map_entry_valid(s8 car);

s32 pp_ctrl_map_entry_valid(s8 car)
{
    {
        u32 row = 0x8013C068u + pp_ld_u8(0x8014A118u + (u32)car * 76u + 1 /*.row*/) * 10u;
        s16 idx = pp_ld_s16(0x8014A0F8u + (u32)car * 2u);
        return pp_ld_s8(row + (u32)idx * 1u) != 23 && pp_ld_s8(0x80114060u + (u32)pp_ld_s8(row + (u32)idx * 1u) * 1u) == 1 && (idx != 2 || pp_ld_s8(row + 2 * 1u) == 25 || pp_ld_s8(row + 2 * 1u) == 19) && (idx < 3 || (pp_ld_s8(row + (u32)idx * 1u) != 19 && pp_ld_s8(row + (u32)idx * 1u) != 25));
    }
}

PPRet pp_thunk_ctrl_map_entry_valid(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_ctrl_map_entry_valid((s8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_ctrl_map_entry_valid = { "ctrl_map_entry_valid", 0x800D8078u, "i", 'i', 32, pp_thunk_ctrl_map_entry_valid, 'g' };
