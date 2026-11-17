/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : rand
 *   ROM addr : 0x8008B2B4   size: 48 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B2B4.c (byte-matched; lock src/blob/func_8008B2B4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/rand.c (see docs/058). */
#include "pp_rt.h"

s32 pp_rand(void);

/* rand @ 0x8008B2B4: mechanically ported by port.py */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

PPRet pp_thunk_rand(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_rand();
    return r;
}
const PPPortInfo pp_info_rand = { "rand", 0x8008B2B4u, "", 'i', 32, pp_thunk_rand, 'g' };
