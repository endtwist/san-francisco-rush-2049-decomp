/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010DF90
 *   ROM addr : 0x8010DF90   size: 364 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/func_8010DF90.c (byte-matched; lock src/blob/func_8010DF90.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/objects/func_8010DF90.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8010DF90(u32 arg0);

/* func_8010DF90 @ 0x8010DF90: mechanically ported by port.py */
void pp_func_8010DF90(u32 arg0)
{
    {
        s8 temp_a2;
        u32 temp_s1;
        temp_a2 = pp_ld_s8(arg0 + 92 * 1u);
        pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) & 65531));
        temp_s1 = pp_ld_u32(arg0 + 108 * 1u);
        if (pp_ld_s8(0x80152B74u + (u32)(temp_a2 * 952) * 1u) >= 0 && (s32)pp_call_i(0x800F7A98u, "ii", "track_coin_collected", 2, pp_ai((u32)(s32)temp_a2), pp_ai((u32)(s32)pp_ld_u16(temp_s1 + 74 * 1u))) == 0)
            {
                pp_call_v(0x800F7C20u, "ii", "linear_interp", 2, pp_ai((u32)(s32)pp_ld_s8(arg0 + 92 * 1u)), pp_ai((u32)(s32)pp_ld_u16(temp_s1 + 74 * 1u)));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(arg0 + 12 * 1u)), pp_ai(1), pp_ai((u32)(1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31))));
                pp_call_v(0x8008AE8Cu, "iii", "scene_node_hide", 3, pp_ai((u32)pp_ld_s32(temp_s1 + 0 * 1u)), pp_ai(1), pp_ai((u32)(1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31))));
                if (pp_st_u16(temp_s1 + 72 * 1u, (u16)(pp_ld_u16(temp_s1 + 72 * 1u) & ~(1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31)))) == 0)
                    {
                        pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) | 128));
                    }
                pp_call_v(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x8011754Cu + (u32)(pp_ld_s16(arg0 + 16 * 1u) * 48) * 1u)), pp_ai((u32)(s32)pp_ld_s8(arg0 + 92 * 1u)), pp_ai(arg0 + 56 * 1u), pp_ai(2));
            }
    }
}

PPRet pp_thunk_func_8010DF90(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8010DF90(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010DF90 = { "func_8010DF90", 0x8010DF90u, "i", 'v', 32, pp_thunk_func_8010DF90, 'g' };
