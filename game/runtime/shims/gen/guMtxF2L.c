/*
 * guMtxF2L — libultra guMtxF2L: converts a float matrix to the fixed-point Mtx format.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x800091E0.
 *
 * ROM: 0x800091E0  guMtxF2L (libultra)
 * Native: the float matrix is a float[4][4] and the fixed-point Mtx 16 words, both through the thunk's buffers (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_guMtxF2L(const f32 mf[4][4], u32 m[16]);

/* Converts the float matrix mf to the fixed-point Mtx format (16.16): the 8 words of integer halves first, then the 8 words of fraction halves; each word packs two elements. */
void pp_guMtxF2L(const f32 mf[4][4], u32 m[16])
{
    s32 i;
    s32 j;
    s32 e1;
    s32 e2;
    u32 *ai = &m[0];
    u32 *af = &m[8];
    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = pp_f2i_s32(mf[i][j * 2] * (f32)65536);
            e2 = pp_f2i_s32(mf[i][j * 2 + 1] * (f32)65536);
            *ai++ = ((u32)e1 & 4294901760u) | (u32)((e2 >> 16) & 65535);
            *af++ = ((u32)(e1 << 16) & 4294901760u) | (u32)(e2 & 65535);
        }
}

PPRet pp_thunk_guMtxF2L(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[1].v.i, 16, &orig);
    f32 *mf = nb_load_f32(a[0].v.i, 16, NULL);
    pp_guMtxF2L((const f32 (*)[4])mf, m);
    nb_store_words(a[1].v.i, m, orig, 16);
    nb_free(mf); nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxF2L = { "guMtxF2L", 0x800091E0u, "ii", 'v', 32, pp_thunk_guMtxF2L, 'g' };
