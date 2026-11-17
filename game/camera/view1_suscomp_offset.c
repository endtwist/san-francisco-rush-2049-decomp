/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : view1_suscomp_offset
 *   ROM addr : 0x800EAFDC   size: 76 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EAFDC.c (byte-matched; lock src/blob/func_800EAFDC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/view1_suscomp_offset.c (see docs/058). */
#include "pp_rt.h"

f32 pp_view1_suscomp_offset(u32 arg0);

/* view1_suscomp_offset @ 0x800EAFDC: mechanically ported by port.py */
f32 pp_view1_suscomp_offset(u32 arg0)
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

PPRet pp_thunk_view1_suscomp_offset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_view1_suscomp_offset(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view1_suscomp_offset = { "view1_suscomp_offset", 0x800EAFDCu, "i", 'f', 32, pp_thunk_view1_suscomp_offset, 'g' };
