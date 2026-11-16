/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80092DCC
 *   ROM addr : 0x80092DCC   size: 96 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80092DCC.c (byte-matched; lock src/blob/func_80092DCC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80092DCC.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_80092DCC(u32 arg0, u32 arg1, u32 arg2);

/* func_80092DCC @ 0x80092DCC: mechanically ported by port.py */
u32 pp_func_80092DCC(u32 arg0, u32 arg1, u32 arg2)
{
    {
        u32 d;
        u32 s;
        u8 c;
        u32 n;
        (d = (u32)(arg0));
        (s = (u32)(arg1));
        (n = (u32)(arg2));
        if ((n != ((u32)(0))))
            {
                do
                    {
                        (c = (u8)(pp_ld_u8(s)));
                        (n--);
                        (d++);
                        (s++);
                        pp_st_s8((d + (u32)((-1)) * 1u), ((s8)(c)));
                        if ((((s32)(c)) == 0))
                            {
                                break;
                            }
                    }
                while ((n != ((u32)(0))));
            }
        while (((n--) > ((u32)(0))))
            {
                pp_st_s8((d++), ((s8)(0)));
            }
        return arg0;
    }
}

PPRet pp_thunk_func_80092DCC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_80092DCC((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_80092DCC = { "func_80092DCC", 0x80092DCCu, "iii", 'i', 32, pp_thunk_func_80092DCC, 'g' };
