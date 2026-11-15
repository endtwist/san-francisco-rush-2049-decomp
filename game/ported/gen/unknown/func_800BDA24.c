/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BDA24
 *   ROM addr : 0x800BDA24   size: 132 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BDA24.c (byte-matched; lock src/blob/func_800BDA24.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BDA24.c (see docs/058). */
#include "pp_rt.h"

u32 pp_func_800BDA24(u32 dl);

/* NOTE: func_800BDA24: K&R `return;` in non-void function -> returns 0 (N64 returns stale v0) */

/* func_800BDA24 @ 0x800BDA24: mechanically ported by port.py */
u32 pp_func_800BDA24(u32 dl)
{
    {
        u8 op;
        for (; ; (dl += (u32)(2) * 4u))
            {
                (op = (u8)(((u8)((((pp_ld_u32((dl + (u32)(0) * 4u)) & 4278190080u)) >> 24)))));
                if (((((((((s32)(op)) & 192)) == 64) || (((((s32)(op)) & 192)) == 128)) || (((((s32)(op)) >= 9) && (((s32)(op)) < 64)))) || (((((s32)(op)) >= 192) && (((s32)(op)) < 214)))))
                    {
                        continue;
                    }
                else
                    if ((((s32)(op)) == 253))
                        {
                            return pp_ld_u32((dl + (u32)(1) * 4u));
                        }
                    else
                        if ((((s32)(op)) == 223))
                            {
                                return 0;
                            }
                        else
                            {
                                continue;
                            }
            }
    }
}

PPRet pp_thunk_func_800BDA24(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800BDA24((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BDA24 = { "func_800BDA24", 0x800BDA24u, "i", 'i', 32, pp_thunk_func_800BDA24, 'g' };
