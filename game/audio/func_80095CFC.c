/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80095CFC
 *   ROM addr : 0x80095CFC   size: 8 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/func_80095CFC.c (byte-matched; lock src/blob/func_80095CFC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80095CFC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_80095CFC(void);

/* func_80095CFC @ 0x80095CFC: mechanically ported by port.py */
void pp_func_80095CFC(void)
{
    {
    }
}

PPRet pp_thunk_func_80095CFC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_80095CFC();
    return r;
}
const PPPortInfo pp_info_func_80095CFC = { "func_80095CFC", 0x80095CFCu, "", 'v', 32, pp_thunk_func_80095CFC, 'g' };
