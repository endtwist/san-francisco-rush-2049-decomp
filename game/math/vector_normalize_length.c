/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vector_normalize_length
 *   ROM addr : 0x8008B4C4   size: 380 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/vector_normalize_length.c (byte-matched; lock src/blob/vector_normalize_length.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/vector_normalize_length.c (see docs/058). */
#include "pp_rt.h"

void pp_vector_normalize_length(u32 dir, u32 m);

/* vector_normalize_length @ 0x8008B4C4: mechanically ported by port.py */
void pp_vector_normalize_length(u32 dir, u32 m)
{
    {
        f32 len;
        f32 inv;
        pp_st_f32(m + 2 * 12u + 0 * 4u, pp_ld_f32(dir + 0 * 4u));
        pp_st_f32(m + 2 * 12u + 1 * 4u, pp_ld_f32(dir + 1 * 4u));
        pp_st_f32(m + 2 * 12u + 2 * 4u, pp_ld_f32(dir + 2 * 4u));
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai(m + 2 * 12u), pp_ai(m + 2 * 12u));
        pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(dir + 2 * 4u));
        pp_st_f32(m + 0 * 12u + 1 * 4u, 0.0f);
        pp_st_f32(m + 0 * 12u + 2 * 4u, -pp_ld_f32(dir + 0 * 4u));
        len = pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai(m + 0 * 12u));
        if (len <= 0.01f)
            {
                pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(0x801141C8u + 0 * 4u));
                pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(0x801141C8u + 1 * 4u));
                pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(0x801141C8u + 2 * 4u));
            }
        else
            {
                inv = 1.0f / len;
                pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(m + 0 * 12u + 0 * 4u) * inv);
                pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(m + 0 * 12u + 1 * 4u) * inv);
                pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(m + 0 * 12u + 2 * 4u) * inv);
            }
        pp_st_f32(m + 1 * 12u + 0 * 4u, pp_ld_f32(m + 2 * 12u + 1 * 4u) * pp_ld_f32(m + 0 * 12u + 2 * 4u) - pp_ld_f32(m + 2 * 12u + 2 * 4u) * pp_ld_f32(m + 0 * 12u + 1 * 4u));
        pp_st_f32(m + 1 * 12u + 1 * 4u, pp_ld_f32(m + 2 * 12u + 2 * 4u) * pp_ld_f32(m + 0 * 12u + 0 * 4u) - pp_ld_f32(m + 2 * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 2 * 4u));
        pp_st_f32(m + 1 * 12u + 2 * 4u, pp_ld_f32(m + 2 * 12u + 0 * 4u) * pp_ld_f32(m + 0 * 12u + 1 * 4u) - pp_ld_f32(m + 2 * 12u + 1 * 4u) * pp_ld_f32(m + 0 * 12u + 0 * 4u));
        pp_st_f32(m + 0 * 12u + 0 * 4u, pp_ld_f32(m + 1 * 12u + 1 * 4u) * pp_ld_f32(m + 2 * 12u + 2 * 4u) - pp_ld_f32(m + 1 * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 1 * 4u));
        pp_st_f32(m + 0 * 12u + 1 * 4u, pp_ld_f32(m + 1 * 12u + 2 * 4u) * pp_ld_f32(m + 2 * 12u + 0 * 4u) - pp_ld_f32(m + 1 * 12u + 0 * 4u) * pp_ld_f32(m + 2 * 12u + 2 * 4u));
        pp_st_f32(m + 0 * 12u + 2 * 4u, pp_ld_f32(m + 1 * 12u + 0 * 4u) * pp_ld_f32(m + 2 * 12u + 1 * 4u) - pp_ld_f32(m + 1 * 12u + 1 * 4u) * pp_ld_f32(m + 2 * 12u + 0 * 4u));
    }
}

PPRet pp_thunk_vector_normalize_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_normalize_length(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_vector_normalize_length = { "vector_normalize_length", 0x8008B4C4u, "ii", 'v', 32, pp_thunk_vector_normalize_length, 'g' };
