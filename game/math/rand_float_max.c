/*
 * rand_float_max — random float in [0, max).
 *
 * Returns rand() * max / 32768. The file holds a private copy of rand (same generator
 * state, 0x8011735C).
 *
 * ROM: 0x8008B2E4 (72 bytes)  rand_float_max
 * ROM: 0x8008B2B4 (48 bytes)  rand
 */
#include "pp_rt.h"

static s32 pp_rand(void);
f32 pp_rand_float_max(f32 max);

static /* rand @ 0x00000000 */
s32 pp_rand(void)
{
    {
        pp_st_s32(0x8011735Cu, pp_ld_s32(0x8011735Cu) * 1103515245 + 12345);
        return (pp_ld_s32(0x8011735Cu) >> 16) & 32767;
    }
}

/* rand_float_max @ 0x8008B2E4 */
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
