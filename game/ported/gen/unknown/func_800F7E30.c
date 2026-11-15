/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F7E30
 *   ROM addr : 0x800F7E30   size: 64 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F7E30.c (byte-matched; lock src/blob/func_800F7E30.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F7E30.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F7E30(s8 row, s8 column, s8 delta);

/* func_800F7E30 @ 0x800F7E30: mechanically ported by port.py */
void pp_func_800F7E30(s8 row, s8 column, s8 delta)
{
    {
        ({ u32 _t1 = ((0x80149428u + (u32)(row) * 4u) + (u32)(column) * 1u); pp_st_s8(_t1, (s8)((s32)pp_ld_s8(_t1) + (s32)(((s32)(delta))))); });
    }
}

PPRet pp_thunk_func_800F7E30(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F7E30((s8)a[0].v.i, (s8)a[1].v.i, (s8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F7E30 = { "func_800F7E30", 0x800F7E30u, "iii", 'v', 32, pp_thunk_func_800F7E30, 'g' };
