/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CCB40
 *   ROM addr : 0x800CCB40   size: 396 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CCB40.c (byte-matched; lock src/blob/func_800CCB40.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CCB40.c (see docs/058). */
#include "pp_rt.h"

s8 pp_func_800CCB40(s32 selector);

/* func_800CCB40 @ 0x800CCB40: mechanically ported by port.py */
s8 pp_func_800CCB40(s32 selector)
{
    {
        switch (selector)
            {
                case 21:
                    return ((s8)(3));
                case 22:
                    return ((s8)(5));
                case 0:
                    return ((s8)(1));
                case 23:
                    return ((s8)(1));
                case 1:
                    return ((s8)(1));
                case 2:
                    return ((s8)(1));
                case 3:
                    return ((s8)(1));
                case 4:
                    return ((s8)(1));
                case 5:
                    return ((s8)(1));
                case 6:
                    return ((s8)(1));
                case 7:
                    return ((s8)(1));
                case 8:
                    return ((s8)(1));
                case 24:
                    return ((s8)(2));
                case 25:
                    return ((s8)(0));
                case 26:
                    return ((s8)(2));
                case 27:
                    return ((s8)(0));
                case 28:
                    return ((s8)(0));
                case 29:
                    return ((s8)(0));
                case 30:
                    return ((s8)(0));
                case 9:
                    return ((s8)(((pp_ld_u32(0x80000300u) == ((u32)(0))) || 0)));
                case 31:
                    return ((s8)(0));
                case 10:
                    return ((s8)(1));
                case 11:
                    return ((s8)(1));
                case 12:
                    return ((s8)(10));
                case 13:
                    return ((s8)(10));
                case 14:
                    return ((s8)(12));
                case 15:
                    return ((s8)(0));
                case 16:
                    return ((s8)(0));
                case 17:
                    return ((s8)(0));
                case 18:
                    return ((s8)(1));
                case 19:
                    return ((s8)(0));
                case 20:
                    return ((s8)(0));
                case 32:
                    return ((s8)(0));
                case 33:
                    return ((s8)(0));
                case 35:
                    return ((s8)(5));
                case 34:
                    return ((s8)(69));
                case 36:
                    return ((s8)(30));
                case 37:
                    return ((s8)(0));
                case 39:
                    return ((s8)(8));
                case 38:
                    return ((s8)(10));
                case 40:
                    return ((s8)(0));
                default:
                    break;
            }
    }
}

PPRet pp_thunk_func_800CCB40(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800CCB40((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CCB40 = { "func_800CCB40", 0x800CCB40u, "i", 'i', 8, pp_thunk_func_800CCB40, 'g' };
