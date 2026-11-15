/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FBED8
 *   ROM addr : 0x800FBED8   size: 84 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800FBED8.c (byte-matched; lock src/blob/func_800FBED8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FBED8.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800FBED8(void);

/* func_800FBED8 @ 0x800FBED8: mechanically ported by port.py */
f32 pp_func_800FBED8(void)
{
    {
        f32 r;
        if (((((pp_ld_s32(0x8014A110u) == 2)) && ((((s32)(pp_ld_s8(0x8014978Cu))) >= 0))) && ((((s32)(pp_ld_s8(0x8014978Cu))) < 6))))
            {
                (r = (f32)(pp_ld_f32(((0x80111754u) + (u32)(pp_ld_s8(0x8014978Cu)) * 4u))));
            }
        else
            {
                (r = (f32)(0x1.2c00000000000p+9f));
            }
        return r;
    }
}

PPRet pp_thunk_func_800FBED8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800FBED8();
    return r;
}
const PPPortInfo pp_info_func_800FBED8 = { "func_800FBED8", 0x800FBED8u, "", 'f', 32, pp_thunk_func_800FBED8, 'g' };
