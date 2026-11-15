/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A7830
 *   ROM addr : 0x800A7830   size: 44 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A7830.c (byte-matched; lock src/blob/func_800A7830.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A7830.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A7830(s16 index, u32 value, u32 unused);

/* func_800A7830 @ 0x800A7830: mechanically ported by port.py */
void pp_func_800A7830(s16 index, u32 value, u32 unused)
{
    {
        pp_st_u32(((0x8012E700u + (u32)(index) * 68u) + 52 /*RecordSlot.value*/), value);
    }
}

PPRet pp_thunk_func_800A7830(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A7830((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A7830 = { "func_800A7830", 0x800A7830u, "iii", 'v', 32, pp_thunk_func_800A7830, 'g' };
