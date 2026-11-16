/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_conditional_call
 *   ROM addr : 0x800D54BC   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/player_conditional_call.c (byte-matched; lock src/blob/player_conditional_call.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/player_conditional_call.c (see docs/058). */
#include "pp_rt.h"

void pp_player_conditional_call(u32 arg0);

/* player_conditional_call @ 0x800D54BC: mechanically ported by port.py */
void pp_player_conditional_call(u32 arg0)
{
    {
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((0)) * 1u)))), (-1));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), (-0x1.0000000000000p+1f));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((8)) * 1u)))), (-0x1.0000000000000p+1f));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((12)) * 1u)))), (-0x1.0000000000000p+1f));
        pp_st_f32(((u32)((((u32)(((u32)(arg0))) + (u32)((16)) * 1u)))), (-0x1.0000000000000p+1f));
    }
}

PPRet pp_thunk_player_conditional_call(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_conditional_call((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_player_conditional_call = { "player_conditional_call", 0x800D54BCu, "i", 'v', 32, pp_thunk_player_conditional_call, 'g' };
