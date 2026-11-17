/*
 * guMtxIdent — libultra guMtxIdent: sets a fixed-point Mtx to the identity.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x8000941C.
 * It builds the identity in floats and converts each entry to 16.16 fixed point (scaled by 65536) inline.
 *
 * ROM: 0x8000941C  guMtxIdent (libultra)
 */
#include "pp_rt.h"

static void pp_guMtxF2L(u32 mf, u32 m);
static void pp_guMtxIdentF(u32 mtx);
void pp_guMtxIdent(u32 mtx);

static /* guMtxF2L @ 0x800091E0 */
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

static /* guMtxIdentF @ 0x80009394 */
void pp_guMtxIdentF(u32 mtx)
{
    {
        s32 i;
        s32 j;
        f32 one = 1.0f;
        f32 zero = 0.0f;
        for (i = 0; i < 4; i++)
            {
                for (j = 0; j < 4; j++)
                    {
                        if (i == j)
                            {
                                pp_st_f32(mtx + (u32)i * 16u + (u32)j * 4u, one);
                            }
                        else
                            {
                                pp_st_f32(mtx + (u32)i * 16u + (u32)j * 4u, zero);
                            }
                    }
            }
    }
}

/* guMtxIdent @ 0x8000941C */
void pp_guMtxIdent(u32 mtx)
{
    PP_FRAME(_fp, 64);
    {
        pp_guMtxIdentF(_fp + 0);
        pp_guMtxF2L(_fp + 0, mtx);
    }
}

PPRet pp_thunk_guMtxIdent(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_guMtxIdent(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_guMtxIdent = { "guMtxIdent", 0x8000941Cu, "i", 'v', 32, pp_thunk_guMtxIdent, 'g' };
