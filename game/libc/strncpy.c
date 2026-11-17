/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : strncpy
 *   ROM addr : 0x80092DCC   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092DCC.c (byte-matched; lock src/blob/func_80092DCC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/libc/strncpy.c (see docs/058). */
#include "pp_rt.h"

u32 pp_strncpy(u32 arg0, u32 arg1, u32 arg2);

/* strncpy @ 0x80092DCC: mechanically ported by port.py */
u32 pp_strncpy(u32 arg0, u32 arg1, u32 arg2)
{
    {
        u32 d;
        u32 s;
        u8 c;
        u32 n;
        d = arg0;
        s = arg1;
        n = arg2;
        if (n != 0)
            {
                do
                    {
                        c = pp_ld_u8(s);
                        n--;
                        d++;
                        s++;
                        pp_st_s8(d + (u32)-1 * 1u, (s8)c);
                        if (c == 0)
                            {
                                break;
                            }
                    }
                while (n != 0);
            }
        while (n-- > 0)
            {
                pp_st_s8(d++, 0);
            }
        return arg0;
    }
}

PPRet pp_thunk_strncpy(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_strncpy(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_strncpy = { "strncpy", 0x80092DCCu, "iii", 'i', 32, pp_thunk_strncpy, 'g' };
