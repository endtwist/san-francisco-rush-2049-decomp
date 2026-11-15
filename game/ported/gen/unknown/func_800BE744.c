/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BE744
 *   ROM addr : 0x800BE744   size: 120 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BE744.c (byte-matched; lock src/blob/func_800BE744.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BE744.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800BE744(u32 string);

/* func_800BE744 @ 0x800BE744: mechanically ported by port.py */
s32 pp_func_800BE744(u32 string)
{
    {
        s32 count = (s32)(0);
        u32 cursor = (u32)(string);
        if ((((s32)(pp_ld_u8(cursor))) == 255))
            {
                (cursor++);
                while ((((s32)(pp_ld_u8((cursor + (u32)(0) * 1u)))) || ((s32)(pp_ld_u8((cursor + (u32)(1) * 1u))))))
                    {
                        (cursor += (u32)(2) * 1u);
                        (count++);
                    }
            }
        else
            {
                while (pp_ld_u8((cursor++)))
                    {
                        (count++);
                    }
            }
        return count;
    }
}

PPRet pp_thunk_func_800BE744(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800BE744((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BE744 = { "func_800BE744", 0x800BE744u, "i", 'i', 32, pp_thunk_func_800BE744, 'g' };
