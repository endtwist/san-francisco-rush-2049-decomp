/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CDDE8
 *   ROM addr : 0x800CDDE8   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CDDE8.c (byte-matched; lock src/blob/func_800CDDE8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/func_800CDDE8.c (see docs/058). */
#include "pp_rt.h"

u8 pp_func_800CDDE8(u32 arg0);

/* func_800CDDE8 @ 0x800CDDE8: mechanically ported by port.py */
u8 pp_func_800CDDE8(u32 arg0)
{
    {
        u32 p;
        p = pp_ld_u32(pp_ld_u32(pp_ld_u32(arg0) + 44 * 1u));
        switch ((s32)pp_ld_u8(p + 71 * 1u))
            {
                case 6:
                    return pp_ld_u8(p + 98 * 1u);
                case 4:
                    return pp_ld_u8(p + 114 * 1u);
                case 5:
                    return pp_ld_u8(p + 134 * 1u);
            }
        return pp_ld_u8(p + 78 * 1u);
    }
}

PPRet pp_thunk_func_800CDDE8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_func_800CDDE8(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CDDE8 = { "func_800CDDE8", 0x800CDDE8u, "i", 'i', 8, pp_thunk_func_800CDDE8, 'g' };
