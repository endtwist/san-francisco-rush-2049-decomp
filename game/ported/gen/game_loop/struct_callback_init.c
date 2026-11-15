/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : struct_callback_init
 *   ROM addr : 0x8010B528   size: 56 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/struct_callback_init.c (byte-matched; lock src/blob/struct_callback_init.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/struct_callback_init.c (see docs/058). */
#include "pp_rt.h"

s32 pp_struct_callback_init(u32 arg0);

/* struct_callback_init @ 0x8010B528: mechanically ported by port.py */
s32 pp_struct_callback_init(u32 arg0)
{
    {
        pp_st_u32(((u32)((((u32)(((u32)(arg0))) + (u32)((4)) * 1u)))), 0x80116DE0u);
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(arg0)));
        pp_st_s32(((u32)((((u32)(((u32)(arg0))) + (u32)((40)) * 1u)))), 0);
        return 1;
    }
}

PPRet pp_thunk_struct_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_struct_callback_init((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_struct_callback_init = { "struct_callback_init", 0x8010B528u, "i", 'i', 32, pp_thunk_struct_callback_init, 'g' };
