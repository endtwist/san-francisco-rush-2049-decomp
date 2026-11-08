/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A35BC
 *   ROM addr : 0x800A35BC   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A35BC.c (byte-matched; lock src/blob/func_800A35BC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A35BC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800A35BC(s32 arg0);

/* func_800A35BC @ 0x800A35BC: mechanically ported by port.py */
u32 pp_func_800A35BC(s32 arg0)
{
    {
        return (((u32)(((pp_ld_s32(((u32)((((u32)(((u32)((((((u32)(((arg0 * 772)))) + 2148794368u)))))) + (u32)((16552)) * 1u))))) + 255)))) >> 8);
    }
}

PPRet pp_thunk_func_800A35BC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800A35BC((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A35BC = { "func_800A35BC", 0x800A35BCu, "i", 'i', 32, pp_thunk_func_800A35BC, 'g' };
