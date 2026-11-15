/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008AD04
 *   ROM addr : 0x8008AD04   size: 68 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008AD04.c (byte-matched; lock src/blob/func_8008AD04.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008AD04.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008AD04(u32 arg0, u32 arg1);

/* func_8008AD04 @ 0x8008AD04: mechanically ported by port.py */
s32 pp_func_8008AD04(u32 arg0, u32 arg1)
{
    {
        s32 v;
        (v = (s32)(((s32)(pp_ld_u8(arg0)))));
        if (((v != 0) && (v == ((s32)(pp_ld_u8(arg1))))))
            {
                do
                    {
                        (v = (s32)(((s32)(pp_ld_u8((arg0 + (u32)(1) * 1u))))));
                        (arg0++);
                        (arg1++);
                    }
                while (((v != 0) && (v == ((s32)(pp_ld_u8(arg1))))));
            }
        return (v - ((s32)(pp_ld_u8(arg1))));
    }
}

PPRet pp_thunk_func_8008AD04(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008AD04((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008AD04 = { "func_8008AD04", 0x8008AD04u, "ii", 'i', 32, pp_thunk_func_8008AD04, 'g' };
