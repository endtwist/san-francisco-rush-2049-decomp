/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FD41C
 *   ROM addr : 0x800FD41C   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800FD41C.c (byte-matched; lock src/blob/func_800FD41C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FD41C.c (see docs/058). */
#include "pp_rt.h"

f32 pp_func_800FD41C(void);

/* func_800FD41C @ 0x800FD41C: mechanically ported by port.py */
f32 pp_func_800FD41C(void)
{
    {
        return (((f32)(((u32)(((pp_ld_u32((0x8002E8E8u + 636 /*.frameCount*/)) - pp_ld_u32(0x80111958u))))))) * pp_ld_f32(0x8002AFB8u));
    }
}

PPRet pp_thunk_func_800FD41C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_func_800FD41C();
    return r;
}
const PPPortInfo pp_info_func_800FD41C = { "func_800FD41C", 0x800FD41Cu, "", 'f', 32, pp_thunk_func_800FD41C, 'g' };
