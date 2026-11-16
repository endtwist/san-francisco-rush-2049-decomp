/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : vector_normalize_length
 *   ROM addr : 0x8008B4C4   size: 380 bytes   image: game (0x80086A50)
 *   subsystem: math
 *   source   : SFRush2049-decomp/src/blob/vector_normalize_length.c (byte-matched; lock src/blob/vector_normalize_length.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/vector_normalize_length.c (see docs/058). */
#include "pp_rt.h"

void pp_vector_normalize_length(u32 dir, u32 m);

/* vector_normalize_length @ 0x8008B4C4: mechanically ported by port.py */
void pp_vector_normalize_length(u32 dir, u32 m)
{
    {
        f32 len;
        f32 inv;
        pp_st_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u), pp_ld_f32((dir + (u32)(0) * 4u)));
        pp_st_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u), pp_ld_f32((dir + (u32)(1) * 4u)));
        pp_st_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u), pp_ld_f32((dir + (u32)(2) * 4u)));
        pp_call_v(0x8008B474u, "ii", "vector_copy_scale", 2, pp_ai((u32)((m + (u32)(2) * 12u))), pp_ai((u32)((m + (u32)(2) * 12u))));
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u), pp_ld_f32((dir + (u32)(2) * 4u)));
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u), 0x0.0p+0f);
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u), (-pp_ld_f32((dir + (u32)(0) * 4u))));
        (len = (f32)(pp_call_f(0x8008B3C8u, "i", "func_8008B3C8", 1, pp_ai((u32)((m + (u32)(0) * 12u))))));
        if ((len <= 0x1.47ae140000000p-7f))
            {
                pp_st_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u), pp_ld_f32((0x801141C8u + (u32)(0) * 4u)));
                pp_st_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u), pp_ld_f32((0x801141C8u + (u32)(1) * 4u)));
                pp_st_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u), pp_ld_f32((0x801141C8u + (u32)(2) * 4u)));
            }
        else
            {
                (inv = (f32)((0x1.0000000000000p+0f / len)));
                ({ u32 _t1 = ((m + (u32)(0) * 12u) + (u32)(0) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) * (f32)(inv))); });
                ({ u32 _t2 = ((m + (u32)(0) * 12u) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) * (f32)(inv))); });
                ({ u32 _t3 = ((m + (u32)(0) * 12u) + (u32)(2) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) * (f32)(inv))); });
            }
        pp_st_f32(((m + (u32)(1) * 12u) + (u32)(0) * 4u), ((pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u))) - (pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u)))));
        pp_st_f32(((m + (u32)(1) * 12u) + (u32)(1) * 4u), ((pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u))) - (pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u)))));
        pp_st_f32(((m + (u32)(1) * 12u) + (u32)(2) * 4u), ((pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u))) - (pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u)))));
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(0) * 4u), ((pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u))) - (pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u)))));
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(1) * 4u), ((pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u))) - (pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(2) * 4u)))));
        pp_st_f32(((m + (u32)(0) * 12u) + (u32)(2) * 4u), ((pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(1) * 4u))) - (pp_ld_f32(((m + (u32)(1) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((m + (u32)(2) * 12u) + (u32)(0) * 4u)))));
    }
}

PPRet pp_thunk_vector_normalize_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_vector_normalize_length((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_vector_normalize_length = { "vector_normalize_length", 0x8008B4C4u, "ii", 'v', 32, pp_thunk_vector_normalize_length, 'g' };
