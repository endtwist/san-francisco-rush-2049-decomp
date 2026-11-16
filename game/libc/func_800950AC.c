/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800950AC
 *   ROM addr : 0x800950AC   size: 116 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_800950AC.c (byte-matched; lock src/blob/func_800950AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800950AC.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_800950AC(u32 s1, u32 s2, u32 n);

/* func_800950AC @ 0x800950AC: mechanically ported by port.py */
s32 pp_func_800950AC(u32 s1, u32 s2, u32 n)
{
    {
        if ((n == ((u32)(0))))
            return 0;
        while ((((n--) != ((u32)(0))) && (((s32)(pp_ld_u8(s1))) == ((s32)(pp_ld_u8(s2))))))
            {
                if ((((n == ((u32)(0))) || (((s32)(pp_ld_u8(s1))) == 0)) || (((s32)(pp_ld_u8(s2))) == 0)))
                    break;
                (s1++);
                (s2++);
            }
        return (((s32)(pp_ld_u8(s1))) - ((s32)(pp_ld_u8(s2))));
    }
}

PPRet pp_thunk_func_800950AC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_800950AC((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800950AC = { "func_800950AC", 0x800950ACu, "iii", 'i', 32, pp_thunk_func_800950AC, 'g' };
