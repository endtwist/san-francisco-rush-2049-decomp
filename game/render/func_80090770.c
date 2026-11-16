/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80090770
 *   ROM addr : 0x80090770   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80090770.c (byte-matched; lock src/blob/func_80090770.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80090770.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80090770(s16 index, u16 value);

/* func_80090770 @ 0x80090770: mechanically ported by port.py */
void pp_func_80090770(s16 index, u16 value)
{
    {
        pp_st_u16(((0x8012E700u + (u32)(index) * 68u) + 20 /*IndexedRecord44.value*/), value);
    }
}

PPRet pp_thunk_func_80090770(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80090770((s16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80090770 = { "func_80090770", 0x80090770u, "ii", 'v', 32, pp_thunk_func_80090770, 'g' };
