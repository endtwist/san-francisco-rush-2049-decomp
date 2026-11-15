/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CDE38
 *   ROM addr : 0x800CDE38   size: 80 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800CDE38.c (byte-matched; lock src/blob/func_800CDE38.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CDE38.c (see docs/058). */
#include "pp_rt.h"

u8 pp_func_800CDE38(u32 arg0);

/* func_800CDE38 @ 0x800CDE38: mechanically ported by port.py */
u8 pp_func_800CDE38(u32 arg0)
{
    {
        u32 p;
        (p = (u32)(pp_ld_u32(pp_ld_u32(((u32)((((u32)(((u32)(pp_ld_u32(arg0)))) + (u32)((44)) * 1u))))))));
        switch (((s32)(pp_ld_u8((p + (u32)(71) * 1u)))))
            {
                case 6:
                    return pp_ld_u8((p + (u32)(99) * 1u));
                case 4:
                    return pp_ld_u8((p + (u32)(115) * 1u));
                case 5:
                    return pp_ld_u8((p + (u32)(135) * 1u));
            }
        return pp_ld_u8((p + (u32)(79) * 1u));
    }
}

PPRet pp_thunk_func_800CDE38(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_func_800CDE38((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CDE38 = { "func_800CDE38", 0x800CDE38u, "i", 'i', 8, pp_thunk_func_800CDE38, 'g' };
