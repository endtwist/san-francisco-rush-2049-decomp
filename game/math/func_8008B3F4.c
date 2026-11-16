/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B3F4
 *   ROM addr : 0x8008B3F4   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B3F4.c (byte-matched; lock src/blob/func_8008B3F4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B3F4.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_8008B3F4(f32 value);

/* func_8008B3F4 @ 0x8008B3F4: mechanically ported by port.py */
f32 pp_func_8008B3F4(f32 value)
{
    {
        if ((value < 0x1.a36e2e0000000p-14f))
            {
                (value = (f32)(0x1.a36e2e0000000p-14f));
            }
        return (0x1.0000000000000p+0f / sqrtf(value));
    }
}

PPRet pp_thunk_func_8008B3F4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_8008B3F4((f32)a[0].v.f);
    return r;
}
const PPPortInfo pp_info_func_8008B3F4 = { "func_8008B3F4", 0x8008B3F4u, "f", 'f', 32, pp_thunk_func_8008B3F4, 'g' };
