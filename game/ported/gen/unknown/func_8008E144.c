/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008E144
 *   ROM addr : 0x8008E144   size: 88 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008E144.c (byte-matched; lock src/blob/func_8008E144.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008E144.c (see docs/058). */
#include "pp_rt.h"

s16 pp_func_8008E144(s16 arg0);

/* func_8008E144 @ 0x8008E144: mechanically ported by port.py */
s16 pp_func_8008E144(s16 arg0)
{
    {
        s16 temp_v1;
        s16 var_v0;
        (var_v0 = (s16)(arg0));
loop_1:
        (temp_v1 = (s16)(var_v0));
        (var_v0 = (s16)(pp_ld_s16((((u32)((((u32)((((u32)((((u32)((0x8012E700u)) + (u32)(((((s32)(var_v0)) * 68))) * 1u)))))) + (u32)(24) * 1u))))))));
        if ((((s32)(var_v0)) >= 0))
            {
                if ((((s32)(var_v0)) != ((s32)(arg0))))
                    {
                        goto loop_1;
                    }
            }
        return temp_v1;
    }
}

PPRet pp_thunk_func_8008E144(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008E144((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008E144 = { "func_8008E144", 0x8008E144u, "i", 'i', 16, pp_thunk_func_8008E144, 'g' };
