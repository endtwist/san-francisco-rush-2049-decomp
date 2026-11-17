/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : option_default_get
 *   ROM addr : 0x800CCB40   size: 396 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CCB40.c (byte-matched; lock src/blob/func_800CCB40.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/option_default_get.c (see docs/058). */
#include "pp_rt.h"

s8 pp_option_default_get(s32 selector);

/* option_default_get @ 0x800CCB40: mechanically ported by port.py */
s8 pp_option_default_get(s32 selector)
{
    {
        switch (selector)
            {
                case 21:
                    return 3;
                case 22:
                    return 5;
                case 0:
                    return 1;
                case 23:
                    return 1;
                case 1:
                    return 1;
                case 2:
                    return 1;
                case 3:
                    return 1;
                case 4:
                    return 1;
                case 5:
                    return 1;
                case 6:
                    return 1;
                case 7:
                    return 1;
                case 8:
                    return 1;
                case 24:
                    return 2;
                case 25:
                    return 0;
                case 26:
                    return 2;
                case 27:
                    return 0;
                case 28:
                    return 0;
                case 29:
                    return 0;
                case 30:
                    return 0;
                case 9:
                    return (s8)(pp_ld_u32(0x80000300u) == 0 || 0);
                case 31:
                    return 0;
                case 10:
                    return 1;
                case 11:
                    return 1;
                case 12:
                    return 10;
                case 13:
                    return 10;
                case 14:
                    return 12;
                case 15:
                    return 0;
                case 16:
                    return 0;
                case 17:
                    return 0;
                case 18:
                    return 1;
                case 19:
                    return 0;
                case 20:
                    return 0;
                case 32:
                    return 0;
                case 33:
                    return 0;
                case 35:
                    return 5;
                case 34:
                    return 69;
                case 36:
                    return 30;
                case 37:
                    return 0;
                case 39:
                    return 8;
                case 38:
                    return 10;
                case 40:
                    return 0;
                default:
                    break;
            }
    }
}

PPRet pp_thunk_option_default_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_option_default_get((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_option_default_get = { "option_default_get", 0x800CCB40u, "i", 'i', 8, pp_thunk_option_default_get, 'g' };
