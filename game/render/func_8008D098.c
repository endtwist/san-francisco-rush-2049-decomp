/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008D098
 *   ROM addr : 0x8008D098   size: 24 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008D098.c (byte-matched; lock src/blob/func_8008D098.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008D098.c (see docs/058). */
#include "pp_rt.h"

void pp_func_8008D098(u32 header, u16 mask);

/* func_8008D098 @ 0x8008D098: mechanically ported by port.py */
void pp_func_8008D098(u32 header, u16 mask)
{
    {
        ({ u32 _t1 = (header + 2 /*Header.flags*/); pp_st_u16(_t1, (u16)((s32)pp_ld_u16(_t1) & (s32)((~((s32)(mask)))))); });
    }
}

PPRet pp_thunk_func_8008D098(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_8008D098((u32)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_8008D098 = { "func_8008D098", 0x8008D098u, "ii", 'v', 32, pp_thunk_func_8008D098, 'g' };
