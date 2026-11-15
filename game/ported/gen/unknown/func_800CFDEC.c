/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800CFDEC
 *   ROM addr : 0x800CFDEC   size: 136 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800EA3F4/group.c (byte-matched; lock src/blob/groups/func_800EA3F4/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800CFDEC.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800CFDEC(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out);

/* func_800CFDEC @ 0x800CFDEC: mechanically ported by port.py */
void pp_func_800CFDEC(u32 a, u32 b, s16 n, f32 lo, f32 hi, f32 t, u32 out)
{
    {
        f32 k;
        s16 i;
        (k = (f32)((hi - lo)));
        if ((hi != lo))
            {
                (k = (f32)((((t - lo)) / k)));
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(n))); (i++))
            {
                pp_st_f32((out + (u32)(i) * 4u), ((((pp_ld_f32((b + (u32)(i) * 4u)) - pp_ld_f32((a + (u32)(i) * 4u)))) * k) + pp_ld_f32((a + (u32)(i) * 4u))));
            }
    }
}

PPRet pp_thunk_func_800CFDEC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800CFDEC((u32)a[0].v.i, (u32)a[1].v.i, (s16)a[2].v.i, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (u32)a[6].v.i);
    return r;
}
const PPPortInfo pp_info_func_800CFDEC = { "func_800CFDEC", 0x800CFDECu, "iiifffi", 'v', 32, pp_thunk_func_800CFDEC, 'g' };
