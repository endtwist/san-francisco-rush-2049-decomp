/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A14FC
 *   ROM addr : 0x800A14FC   size: 16 bytes   image: game (0x80086A50)
 *   subsystem: modes
 *   source   : SFRush2049-decomp/src/blob/func_800A14FC.c (byte-matched; lock src/blob/func_800A14FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A14FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A14FC(void);

/* func_800A14FC @ 0x800A14FC: mechanically ported by port.py */
void pp_func_800A14FC(void)
{
    {
        pp_st_s8(0x8011EAE4u, ((s8)(1)));
    }
}

PPRet pp_thunk_func_800A14FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A14FC();
    return r;
}
const PPPortInfo pp_info_func_800A14FC = { "func_800A14FC", 0x800A14FCu, "", 'v', 32, pp_thunk_func_800A14FC, 'g' };
