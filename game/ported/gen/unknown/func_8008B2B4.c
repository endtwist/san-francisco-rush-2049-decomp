/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8008B2B4
 *   ROM addr : 0x8008B2B4   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B2B4.c (byte-matched; lock src/blob/func_8008B2B4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8008B2B4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8008B2B4(void);

/* func_8008B2B4 @ 0x8008B2B4: mechanically ported by port.py */
s32 pp_func_8008B2B4(void)
{
    {
        pp_st_s32(0x8011735Cu, ((pp_ld_s32(0x8011735Cu) * 1103515245) + 12345));
        return (((pp_ld_s32(0x8011735Cu) >> 16)) & 32767);
    }
}

PPRet pp_thunk_func_8008B2B4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8008B2B4();
    return r;
}
const PPPortInfo pp_info_func_8008B2B4 = { "func_8008B2B4", 0x8008B2B4u, "", 'i', 32, pp_thunk_func_8008B2B4, 'g' };
