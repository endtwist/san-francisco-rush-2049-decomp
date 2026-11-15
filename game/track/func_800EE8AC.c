/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800EE8AC
 *   ROM addr : 0x800EE8AC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800EE8AC.c (byte-matched; lock src/blob/func_800EE8AC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800EE8AC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800EE8AC(void);

/* func_800EE8AC @ 0x800EE8AC: mechanically ported by port.py */
void pp_func_800EE8AC(void)
{
    {
    }
}

PPRet pp_thunk_func_800EE8AC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800EE8AC();
    return r;
}
const PPPortInfo pp_info_func_800EE8AC = { "func_800EE8AC", 0x800EE8ACu, "", 'v', 32, pp_thunk_func_800EE8AC, 'g' };
