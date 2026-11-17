/*
 * guMtxF2L — libultra guMtxF2L: converts a float matrix to the fixed-point Mtx format.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x800091E0.
 *
 * ROM: 0x800091E0  guMtxF2L (libultra)
 */
#include "pp_rt.h"

void pp_guMtxF2L(u32 mf, u32 m);

/* guMtxF2L @ 0x800091E0 */
void pp_guMtxF2L(u32 mf, u32 m)
{
    {
        s32 i;
        s32 j;
        s32 e1;
        s32 e2;
        u32 ai;
        u32 af;
        ai = m + 0 * 16u + 0 * 4u;
        af = m + 2 * 16u + 0 * 4u;
        for (i = 0; i < 4; i++)
            for (j = 0; j < 2; j++)
                {
                    e1 = pp_f2i_s32(pp_ld_f32(mf + (u32)i * 16u + (u32)(j * 2) * 4u) * (f32)65536);
                    e2 = pp_f2i_s32(pp_ld_f32(mf + (u32)i * 16u + (u32)(j * 2 + 1) * 4u) * (f32)65536);
                    pp_st_s32(({ u32 _o = ai; ai += 4u; _o; }), (s32)(((u32)e1 & 4294901760u) | (u32)((e2 >> 16) & 65535)));
                    pp_st_s32(({ u32 _o = af; af += 4u; _o; }), (s32)(((u32)(e1 << 16) & 4294901760u) | (u32)(e2 & 65535)));
                }
    }
}

PPRet pp_thunk_guMtxF2L(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxF2L(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxF2L = { "guMtxF2L", 0x800091E0u, "ii", 'v', 32, pp_thunk_guMtxF2L, 'g' };
