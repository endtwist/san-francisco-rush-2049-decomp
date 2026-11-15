/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800BEA3C
 *   ROM addr : 0x800BEA3C   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800BEA3C.c (byte-matched; lock src/blob/func_800BEA3C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800BEA3C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800BEA3C(u32 _a_first_w0, u32 _a_second_w0);

/* func_800BEA3C @ 0x800BEA3C: mechanically ported by port.py */
void pp_func_800BEA3C(u32 _a_first_w0, u32 _a_second_w0)
{
    PP_FRAME(_fp, 8);
    pp_st_u32(_fp + 0, _a_first_w0);
    pp_st_u32(_fp + 4, _a_second_w0);
    {
        pp_copy(0x80118E28u, (_fp + 0), 4u);
        pp_copy(0x80118E2Cu, (_fp + 4), 4u);
    }
}

PPRet pp_thunk_func_800BEA3C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800BEA3C((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800BEA3C = { "func_800BEA3C", 0x800BEA3Cu, "ii", 'v', 32, pp_thunk_func_800BEA3C, 'g' };
