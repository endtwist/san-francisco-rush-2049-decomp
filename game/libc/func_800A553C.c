/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A553C
 *   ROM addr : 0x800A553C   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A553C.c (byte-matched; lock src/blob/func_800A553C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A553C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A553C(u32 out, u16 x, u16 y, u16 z, u16 w);

/* func_800A553C @ 0x800A553C: mechanically ported by port.py */
void pp_func_800A553C(u32 out, u16 x, u16 y, u16 z, u16 w)
{
    {
        pp_st_u16((out + (u32)(0) * 2u), x);
        pp_st_u16((out + (u32)(1) * 2u), y);
        pp_st_u16((out + (u32)(2) * 2u), z);
        pp_st_u16((out + (u32)(3) * 2u), w);
    }
}

PPRet pp_thunk_func_800A553C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A553C((u32)a[0].v.i, (u16)a[1].v.i, (u16)a[2].v.i, (u16)a[3].v.i, (u16)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A553C = { "func_800A553C", 0x800A553Cu, "iiiii", 'v', 32, pp_thunk_func_800A553C, 'g' };
