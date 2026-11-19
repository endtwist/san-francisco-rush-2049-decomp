/*
 * guMtxIdentF — libultra guMtxIdentF: sets a float 4x4 matrix to the identity.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80009394.
 *
 * ROM: 0x80009394  guMtxIdentF (libultra)
 * Native: a float[4][4] through the thunk's buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_guMtxIdentF(f32 mf[4][4]);

/* Sets the float matrix mf to the identity. */
void pp_guMtxIdentF(f32 mf[4][4])
{
    s32 i;
    s32 j;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] = i == j ? 1.0f : 0.0f;
}

PPRet pp_thunk_guMtxIdentF(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *orig, *mf = nb_load_f32(a[0].v.i, 16, &orig);
    pp_guMtxIdentF((f32 (*)[4])mf);
    nb_store_words(a[0].v.i, mf, orig, 16);
    nb_free(mf); free(orig);
    return r;
}
const PPPortInfo pp_info_guMtxIdentF = { "guMtxIdentF", 0x80009394u, "i", 'v', 32, pp_thunk_guMtxIdentF, 'g' };
