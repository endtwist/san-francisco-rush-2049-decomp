/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A44DC
 *   ROM addr : 0x800A44DC   size: 12 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A44DC.c (byte-matched; lock src/blob/func_800A44DC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A44DC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A44DC(void);

/* func_800A44DC @ 0x800A44DC: mechanically ported by port.py */
void pp_func_800A44DC(void)
{
    {
        pp_st_s8(0x8011EAE0u, ((s8)(0)));
    }
}

PPRet pp_thunk_func_800A44DC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A44DC();
    return r;
}
const PPPortInfo pp_info_func_800A44DC = { "func_800A44DC", 0x800A44DCu, "", 'v', 32, pp_thunk_func_800A44DC, 'g' };
