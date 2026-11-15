/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : draw_number
 *   ROM addr : 0x800C760C   size: 440 bytes   image: game (0x80086A50)
 *   subsystem: render
 *   source   : SFRush2049-decomp/src/blob/groups/draw_number/dn.c (byte-matched; lock src/blob/groups/draw_number/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/draw_number.c (see docs/058). */
#include "pp_rt.h"

void pp_draw_number(u32 p, s32 idx);

/* draw_number @ 0x800C760C: mechanically ported by port.py */
void pp_draw_number(u32 p, s32 idx)
{
    {
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(0)))), pp_ai((u32)(pp_ld_s8((0x8011103Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(1)))), pp_ai((u32)(pp_ld_s8((0x80111080u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(2)))), pp_ai((u32)(pp_ld_s8((0x8011119Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(3)))), pp_ai((u32)(pp_ld_s8((0x80111230u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(4)))), pp_ai((u32)(pp_ld_s8((0x8011128Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(5)))), pp_ai((u32)(pp_ld_s8((0x80111604u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(6)))), pp_ai((u32)(pp_ld_s8((0x80111648u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(7)))), pp_ai((u32)(pp_ld_s8((0x8011168Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(8)))), pp_ai((u32)(pp_ld_s8((0x8011157Cu + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(9)))), pp_ai((u32)(pp_ld_s8((0x801115C0u + (u32)(idx) * 1u)))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(10)))), pp_ai((u32)(pp_f2i_s8((((pp_ld_f32((0x801112DCu + (u32)(idx) * 4u)) * 0x1.9000000000000p+6f) - 0x1.2c00000000000p+6f))))));
        pp_call_v(0x800C7578u, "iiii", "func_800C7578", 4, pp_ai((u32)(p)), pp_ai((u32)(((u8)(idx)))), pp_ai((u32)(((u8)(11)))), pp_ai((u32)(pp_f2i_s8((((pp_ld_f32((0x801113E0u + (u32)(idx) * 4u)) * 0x1.9000000000000p+6f) - 0x1.2c00000000000p+6f))))));
    }
}

PPRet pp_thunk_draw_number(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_draw_number((u32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_draw_number = { "draw_number", 0x800C760Cu, "ii", 'v', 32, pp_thunk_draw_number, 'g' };
