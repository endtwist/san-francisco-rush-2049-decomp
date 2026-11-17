/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : rand_float_max
 *   ROM addr : 0x8008B2E4   size: 72 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8008B2E4.c (byte-matched; lock src/blob/func_8008B2E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/rand_float_max.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_rand(void);
f32 pp_rand_float_max(f32 max);

static /* rand @ 0x00000000: mechanically ported by port.py */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

/* rand_float_max @ 0x8008B2E4: mechanically ported by port.py */
f32 pp_rand_float_max(f32 max)
{
    {
        f32 rannum;
        rannum = ((f32)(pp_rand() & 32767) * max) / 32768.0f;
        return rannum;
    }
}

PPRet pp_thunk_rand_float_max(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_rand_float_max(a[0].v.f);
    return r;
}
const PPPortInfo pp_info_rand_float_max = { "rand_float_max", 0x8008B2E4u, "f", 'f', 32, pp_thunk_rand_float_max, 'g' };
