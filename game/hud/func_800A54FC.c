/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800A54FC
 *   ROM addr : 0x800A54FC   size: 28 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800A54FC.c (byte-matched; lock src/blob/func_800A54FC.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800A54FC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800A54FC(void);

/* func_800A54FC @ 0x800A54FC: mechanically ported by port.py */
void pp_func_800A54FC(void)
{
    {
        pp_st_u16(0x80140618u, ((u16)(0)));
        pp_st_s32(0x801406B8u, ((s32)(0x8011EA18u)));
    }
}

PPRet pp_thunk_func_800A54FC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800A54FC();
    return r;
}
const PPPortInfo pp_info_func_800A54FC = { "func_800A54FC", 0x800A54FCu, "", 'v', 32, pp_thunk_func_800A54FC, 'g' };
