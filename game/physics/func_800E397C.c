/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E397C
 *   ROM addr : 0x800E397C   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: physics
 *   source   : SFRush2049-decomp/src/blob/func_800E397C.c (byte-matched; lock src/blob/func_800E397C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E397C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E397C(void);

/* func_800E397C @ 0x800E397C: mechanically ported by port.py */
void pp_func_800E397C(void)
{
    {
    }
}

PPRet pp_thunk_func_800E397C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E397C();
    return r;
}
const PPPortInfo pp_info_func_800E397C = { "func_800E397C", 0x800E397Cu, "", 'v', 32, pp_thunk_func_800E397C, 'g' };
