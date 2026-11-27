/*
 * nat_gu.c -- libultra's gu matrix routines on native matrices (nat_lib.h): the float matrices are f32[4][4], a fixed-point Mtx is a GuMtx.
 * The sine, cosine and square root are the ROM's (nat_sinf, nat_cosf, nat_sqrtf).
 *
 * ROM: 0x80009394 guMtxIdentF
 * ROM: 0x800091E0 guMtxF2L
 * ROM: 0x8000941C guMtxIdent
 * ROM: 0x80008BB4 guOrtho
 * ROM: 0x80008E50 guPerspective
 * ROM: 0x80008EB0 guLookAtF
 */
#include "native/nat_lib.h"

extern f64 gOrthoScale;         /*: degrees to radians, the factor guPerspectiveF applies to the field of view */

/* guMtxIdentF @ 0x80009394 */
void nat_guMtxIdentF(f32 mf[4][4])
{
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] = i == j ? 1.0f : 0.0f;
}

/* guMtxF2L @ 0x800091E0: the float matrix to the fixed-point Mtx format (16.16): the 8 words of integer halves first, then the 8 words of
 * fraction halves; each word packs two elements. */
void nat_guMtxF2L(const f32 mf[4][4], GuMtx *m)
{
    s32 i;
    s32 j;
    s32 e1;
    s32 e2;
    u32 *ai = &m->w[0];
    u32 *af = &m->w[8];

    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            e1 = pp_f2i_s32(mf[i][j * 2] * (f32)65536);
            e2 = pp_f2i_s32(mf[i][j * 2 + 1] * (f32)65536);
            *ai++ = ((u32)e1 & 4294901760u) | (u32)((e2 >> 16) & 65535);
            *af++ = (((u32)e1 << 16) & 4294901760u) | (u32)(e2 & 65535);   /* the shift on the unsigned word (a negative s32 shifted left is undefined) */
        }
}

/* guMtxIdent @ 0x8000941C: a float identity converted by guMtxF2L */
void nat_guMtxIdent(GuMtx *m)
{
    f32 mf[4][4];

    nat_guMtxIdentF(mf);
    nat_guMtxF2L((const f32 (*)[4])mf, m);
}

/* guOrthoF @ 0x80008A60: the orthographic projection of the box (l, r, b, t, n, f), every element times `scale`. */
void nat_guOrthoF(f32 mf[4][4], f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    s32 i;
    s32 j;

    nat_guMtxIdentF(mf);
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

/* guOrtho @ 0x80008BB4 */
void nat_guOrtho(GuMtx *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale)
{
    f32 mf[4][4];

    nat_guOrthoF(mf, l, r, b, t, n, f, scale);
    nat_guMtxF2L((const f32 (*)[4])mf, m);
}

/* guPerspectiveF @ 0x80008C20: the perspective projection (field of view in degrees times gOrthoScale, aspect ratio, near and far planes), every
 * element times `scale`; the optional *persp_norm gets the normalization 2 * 65536 / (near + far), 65535 when near + far <= 2, at least 1. */
void nat_guPerspectiveF(f32 mf[4][4], u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    f32 cot;
    s32 i;
    s32 j;

    nat_guMtxIdentF(mf);
    fovy = (f32)(fovy * gOrthoScale);
    cot = nat_cosf(fovy / (f32)2) / nat_sinf(fovy / (f32)2);
    mf[0][0] = cot / aspect;
    mf[1][1] = cot;
    mf[2][2] = (near + far) / (near - far);
    mf[2][3] = (f32)-1;
    mf[3][2] = (((f32)2 * near) * far) / (near - far);
    mf[3][3] = (f32)0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] = mf[i][j] * scale;
    if (persp_norm != NULL) {
        if (near + far <= 2.0) {
            *persp_norm = 65535;
        } else {
            *persp_norm = pp_f2i_u16((2.0 * 65536.0) / (near + far));
            if (*persp_norm == 0)
                *persp_norm = 1;
        }
    }
}

/* guPerspective @ 0x80008E50 */
void nat_guPerspective(GuMtx *m, u16 *persp_norm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale)
{
    f32 mf[4][4];

    nat_guPerspectiveF(mf, persp_norm, fovy, aspect, near, far, scale);
    nat_guMtxF2L((const f32 (*)[4])mf, m);
}

/* guLookAtF @ 0x80008EB0 */
void nat_guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
    f32 len;
    f32 xLook;
    f32 yLook;
    f32 zLook;
    f32 xRight;
    f32 yRight;
    f32 zRight;

    nat_guMtxIdentF(mf);
    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;
    len = (f32)(-1.0 / nat_sqrtf((xLook * xLook + yLook * yLook) + zLook * zLook));
    xLook = xLook * len;
    yLook = yLook * len;
    zLook = zLook * len;
    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = (f32)(1.0 / nat_sqrtf((xRight * xRight + yRight * yRight) + zRight * zRight));
    xRight = xRight * len;
    yRight = yRight * len;
    zRight = zRight * len;
    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    len = (f32)(1.0 / nat_sqrtf((xUp * xUp + yUp * yUp) + zUp * zUp));
    xUp = xUp * len;
    yUp = yUp * len;
    zUp = zUp * len;
    mf[0][0] = xRight;
    mf[1][0] = yRight;
    mf[2][0] = zRight;
    mf[3][0] = -((xEye * xRight + yEye * yRight) + zEye * zRight);
    mf[0][1] = xUp;
    mf[1][1] = yUp;
    mf[2][1] = zUp;
    mf[3][1] = -((xEye * xUp + yEye * yUp) + zEye * zUp);
    mf[0][2] = xLook;
    mf[1][2] = yLook;
    mf[2][2] = zLook;
    mf[3][2] = -((xEye * xLook + yEye * yLook) + zEye * zLook);
    mf[0][3] = (f32)0;
    mf[1][3] = (f32)0;
    mf[2][3] = (f32)0;
    mf[3][3] = (f32)1;
}
