/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095CE8
 *   ROM addr : 0x80095CE8   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095CE8.c (byte-matched; lock src/blob/func_80095CE8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095CE8.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_80095CE8(void);

/* func_80095CE8 @ 0x80095CE8: mechanically ported by port.py */
f32 pp_func_80095CE8(void)
{
    {
        return pp_ld_f32(0x80152748u);
    }
}

PPRet pp_thunk_func_80095CE8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_80095CE8();
    return r;
}
const PPPortInfo pp_info_func_80095CE8 = { "func_80095CE8", 0x80095CE8u, "", 'f', 32, pp_thunk_func_80095CE8, 'g' };
