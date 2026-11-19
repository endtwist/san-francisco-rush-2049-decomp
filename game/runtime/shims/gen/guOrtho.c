/*
 * guOrtho — libultra guOrtho: builds an orthographic projection matrix (fixed-point Mtx).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80008BB4.
 *
 * ROM: 0x80008BB4  guOrtho (libultra)
 * Native: the 64-byte frame of the original is a local float[4][4]; guMtxIdentF and guMtxF2L (units of this batch) are called directly; the Mtx is 16 words through the thunk's buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

void pp_guMtxIdentF(f32 mf[4][4]);                    /* game/runtime/shims/gen/guMtxIdentF.c */
void pp_guMtxF2L(const f32 mf[4][4], u32 m[16]);       /* game/runtime/shims/gen/guMtxF2L.c */
void pp_guOrtho(u32 m[16], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);

/* guOrthoF @ 0x80008A60: the orthographic projection of the box (l, r, b, t, n, f) in float matrix mf, every element times `scale`. */
static void guOrthoF(f32 mf[4][4], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    s32 i;
    s32 j;
    pp_guMtxIdentF(mf);
    mf[0][0] = (f32)2 / (r - l);
    mf[1][1] = (f32)2 / (t - b);
    mf[2][2] = (f32)-2 / (f - n);
    mf[3][0] = -(r + l) / (r - l);
    mf[3][1] = -(t + b) / (t - b);
    mf[3][2] = -(f + n) / (f - n);
    mf[3][3] = (f32)1;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] = mf[i][j] * scale;
}

/* The orthographic projection of the box (l, r, b, t, n, f) as a fixed-point Mtx m. */
void pp_guOrtho(u32 m[16], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    f32 mf[4][4];
    guOrthoF(mf, l, r, b, t, n, f, scale);
    pp_guMtxF2L((const f32 (*)[4])mf, m);
}

PPRet pp_thunk_guOrtho(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    pp_guOrtho(m, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f);
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guOrtho = { "guOrtho", 0x80008BB4u, "ifffffff", 'v', 32, pp_thunk_guOrtho, 'g' };
