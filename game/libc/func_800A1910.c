/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A1910
 *   ROM addr : 0x800A1910   size: 300 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A1910.c (byte-matched; lock src/blob/func_800A1910.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A1910.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800A1910(u32 memory, u32 right, s32 count);

/* func_800A1910 @ 0x800A1910: mechanically ported by port.py */
s32 pp_func_800A1910(u32 memory, u32 right, s32 count)
{
    {
        if ((count != 0))
            {
                u32 left = (u32)(((u32)(memory)));
                do
                    {
                        if ((((s32)(pp_ld_u8((left++)))) != ((s32)(pp_ld_u8((right++))))))
                            return (((s32)(pp_ld_u8((--left)))) - ((s32)(pp_ld_u8((--right)))));
                    }
                while (((--count) != 0));
            }
        return 0;
    }
}

PPRet pp_thunk_func_800A1910(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800A1910((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A1910 = { "func_800A1910", 0x800A1910u, "iii", 'i', 32, pp_thunk_func_800A1910, 'g' };
