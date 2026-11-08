/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D0A1C
 *   ROM addr : 0x800D0A1C   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/func_800D0A1C.c (byte-matched; lock src/blob/func_800D0A1C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D0A1C.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800D0A1C(u32 arg0);

/* func_800D0A1C @ 0x800D0A1C: mechanically ported by port.py */
f32 pp_func_800D0A1C(u32 arg0)
{
    {
        return pp_ld_f32(((0x8011121Cu) + (u32)(pp_ld_s8(((u32)((((u32)(((u32)(arg0))) + (u32)((13)) * 1u)))))) * 4u));
    }
}

PPRet pp_thunk_func_800D0A1C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800D0A1C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800D0A1C = { "func_800D0A1C", 0x800D0A1Cu, "i", 'f', 32, pp_thunk_func_800D0A1C, 'g' };
