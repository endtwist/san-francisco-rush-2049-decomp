/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092B80
 *   ROM addr : 0x80092B80   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092B80.c (byte-matched; lock src/blob/func_80092B80.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092B80.c (see docs/058). */
#include "pp_rt.h"

u16 pp_func_80092B80(s16 arg0, u8 arg1);

/* func_80092B80 @ 0x80092B80: mechanically ported by port.py */
u16 pp_func_80092B80(s16 arg0, u8 arg1)
{
    {
        if ((((s32)(arg1)) == 13))
            {
                return pp_ld_u16(0x801428FAu);
            }
        return pp_ld_u16(((((u32)((0x801427C0u)))) + (u32)((((s32)(arg0)) * 3)) * 2u));
    }
}

PPRet pp_thunk_func_80092B80(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80092B80((s16)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092B80 = { "func_80092B80", 0x80092B80u, "ii", 'i', 16, pp_thunk_func_80092B80, 'g' };
