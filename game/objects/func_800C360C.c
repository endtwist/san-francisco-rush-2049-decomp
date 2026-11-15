/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C360C
 *   ROM addr : 0x800C360C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800C360C.c (byte-matched; lock src/blob/func_800C360C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C360C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C360C(void);

/* func_800C360C @ 0x800C360C: mechanically ported by port.py */
void pp_func_800C360C(void)
{
    {
    }
}

PPRet pp_thunk_func_800C360C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C360C();
    return r;
}
const PPPortInfo pp_info_func_800C360C = { "func_800C360C", 0x800C360Cu, "", 'v', 32, pp_thunk_func_800C360C, 'g' };
