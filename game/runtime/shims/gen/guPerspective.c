/*
 * guPerspective — libultra guPerspective: builds a perspective projection matrix (fixed-point Mtx).
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80008E50.
 *
 * ROM: 0x80008E50  guPerspective (libultra)
 * Native: the 64-byte frame of the original is a local float[4][4]; guMtxIdentF and guMtxF2L (units of this batch) are called directly; sinf and cosf stay registry calls; the Mtx is 16 words and perspNorm a u16 pointer (NULL allowed) through the thunk's buffers (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

void pp_guMtxIdentF(f32 mf[4][4]);                    /* game/runtime/shims/gen/guMtxIdentF.c */
void pp_guMtxF2L(const f32 mf[4][4], u32 m[16]);       /* game/runtime/shims/gen/guMtxF2L.c */
void pp_guPerspective(u32 m[16], u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);

/* guPerspectiveF @ 0x80008C20: the perspective projection (field of view in degrees times gOrthoScale, aspect ratio, near and far planes) in float matrix mf, every element times `scale`; the optional *perspNorm gets the normalization 2 * 65536 / (near + far), 65535 when near + far <= 2, at least 1. */
static void guPerspectiveF(f32 mf[4][4], u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    f32 cot;
    s32 i;
    s32 j;
    pp_guMtxIdentF(mf);
    fovy = (f32)(fovy * gOrthoScale);
    cot = rom_cosf(fovy / (f32)2) / rom_sinf(fovy / (f32)2);
    mf[0][0] = cot / aspect;
    mf[1][1] = cot;
    mf[2][2] = (near + far) / (near - far);
    mf[2][3] = (f32)-1;
    mf[3][2] = (((f32)2 * near) * far) / (near - far);
    mf[3][3] = (f32)0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] = mf[i][j] * scale;
    if (perspNorm != NULL) {
        if (near + far <= 2.0) {
            *perspNorm = 65535;
        } else {
            *perspNorm = pp_f2i_u16((2.0 * 65536.0) / (near + far));
            if (*perspNorm == 0)
                *perspNorm = 1;
        }
    }
}

/* The perspective projection as a fixed-point Mtx m. */
void pp_guPerspective(u32 m[16], u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    f32 mf[4][4];
    guPerspectiveF(mf, perspNorm, fovy, aspect, near, far, scale);
    pp_guMtxF2L((const f32 (*)[4])mf, m);
}

PPRet pp_thunk_guPerspective(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    u32 *orig, *m = nb_load_words(a[0].v.i, 16, &orig);
    u16 norm = 0;
    pp_guPerspective(m, a[1].v.i != 0 ? &norm : NULL, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f);
    if (a[1].v.i != 0) {
        nb_put8(a[1].v.i, (u8)(norm >> 8));
        nb_put8(a[1].v.i + 1, (u8)norm);
    }
    nb_store_words(a[0].v.i, m, orig, 16);
    nb_free(m); free(orig);
    return r;
}
const PPPortInfo pp_info_guPerspective = { "guPerspective", 0x80008E50u, "iifffff", 'v', 32, pp_thunk_guPerspective, 'g' };
