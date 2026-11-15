/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800B669C
 *   ROM addr : 0x800B669C   size: 20 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800B669C.c (byte-matched; lock src/blob/func_800B669C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800B669C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800B669C(u32 first, u32 second);

/* func_800B669C @ 0x800B669C: mechanically ported by port.py */
void pp_func_800B669C(u32 first, u32 second)
{
    {
        u32 p = (u32)(0x80118E20u);
        pp_st_u32((p + 0 /*.first*/), first);
        pp_st_u32((p + 4 /*.second*/), second);
    }
}

PPRet pp_thunk_func_800B669C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800B669C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800B669C = { "func_800B669C", 0x800B669Cu, "ii", 'v', 32, pp_thunk_func_800B669C, 'g' };
