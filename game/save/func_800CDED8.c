/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CDED8
 *   ROM addr : 0x800CDED8   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CDED8.c (byte-matched; lock src/blob/func_800CDED8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CDED8.c (see docs/058). */
#include "pp_rt.h"

u8 pp_func_800CDED8(u32 arg0);

/* func_800CDED8 @ 0x800CDED8: mechanically ported by port.py */
u8 pp_func_800CDED8(u32 arg0)
{
    {
        return pp_ld_u8(((u32)((((u32)(((u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((44)) * 1u))))))))) + (u32)((71)) * 1u)))));
    }
}

PPRet pp_thunk_func_800CDED8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CDED8((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CDED8 = { "func_800CDED8", 0x800CDED8u, "i", 'i', 8, pp_thunk_func_800CDED8, 'g' };
