/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EAFDC
 *   ROM addr : 0x800EAFDC   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EAFDC.c (byte-matched; lock src/blob/func_800EAFDC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/func_800EAFDC.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800EAFDC(u32 arg0);

/* func_800EAFDC @ 0x800EAFDC: mechanically ported by port.py */
f32 pp_func_800EAFDC(u32 arg0)
{
    {
        f32 t = 0.0f;
        if (pp_ld_f32(0x80124518u))
            {
            }
        t = (pp_ld_f32(arg0 + 1884 * 1u) + pp_ld_f32(arg0 + 1888 * 1u)) * 0.5f;
        if (pp_ld_f32(0x80124518u) < t)
            {
                return t - pp_ld_f32(0x80124518u);
            }
        return 0.0f;
    }
}

PPRet pp_thunk_func_800EAFDC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800EAFDC(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800EAFDC = { "func_800EAFDC", 0x800EAFDCu, "i", 'f', 32, pp_thunk_func_800EAFDC, 'g' };
