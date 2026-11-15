/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A785C
 *   ROM addr : 0x800A785C   size: 40 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A785C.c (byte-matched; lock src/blob/func_800A785C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A785C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A785C(s16 index, u32 value);

/* func_800A785C @ 0x800A785C: mechanically ported by port.py */
void pp_func_800A785C(s16 index, u32 value)
{
    {
        pp_st_u32(((0x8012E738u + (u32)(index) * 68u) + 0 /*Slot.value*/), value);
    }
}

PPRet pp_thunk_func_800A785C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A785C((s16)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800A785C = { "func_800A785C", 0x800A785Cu, "ii", 'v', 32, pp_thunk_func_800A785C, 'g' };
