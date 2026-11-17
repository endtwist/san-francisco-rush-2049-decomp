/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : atan2f
 *   ROM addr : 0x8008C768   size: 268 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008C768.c (byte-matched; lock src/blob/func_8008C768.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/atan2f.c (see docs/058). */
#include "pp_rt.h"

f32 pp_atan2f(f32 y, f32 x);

/* atan2f @ 0x8008C768: mechanically ported by port.py */
f32 pp_atan2f(f32 y, f32 x)
{
    {
        if (y == y + x)
            {
                if (y == 0.0f)
                    {
                        return (f32)0;
                    }
                if (y > 0.0f)
                    {
                        return pp_ld_f32(0x801238F4u);
                    }
                return pp_ld_f32(0x801238F8u);
            }
        if (x < 0.0f)
            {
                if (y >= 0.0f)
                    {
                        return pp_ld_f32(0x801238FCu) - pp_call_f(0x8008C680u, "f", "atanf_pos", 1, pp_af(-y / x));
                    }
                return pp_call_f(0x8008C680u, "f", "atanf_pos", 1, pp_af(y / x)) + pp_ld_f32(0x80123900u);
            }
        if (y > (f32)0)
            {
                return pp_call_f(0x8008C720u, "f", "atanf", 1, pp_af(y / x));
            }
        return -pp_call_f(0x8008C720u, "f", "atanf", 1, pp_af(-y / x));
    }
}

PPRet pp_thunk_atan2f(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_atan2f(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_atan2f = { "atan2f", 0x8008C768u, "ff", 'f', 32, pp_thunk_atan2f, 'g' };
