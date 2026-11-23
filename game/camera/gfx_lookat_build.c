/*
 * gfx_lookat_build — builds a 4x4 look-at matrix from an eye, a target and an up vector.
 *
 * Normalises the look direction (inv_sqrt_clamped is a reciprocal square root
 * with a lower bound), forms the right and up vectors by cross products and
 * writes the matrix into l, as libultra's guLookAtF does.
 *
 * ROM: 0x8009C5E0 (784 bytes)
 */
#include "native/types.h"
#include "native/gu_types.h"

void pp_gfx_lookat_build(GuLookAt *l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
static f32 pp_inv_sqrt_clamped(f32 value);

/* a direction component as the signed 1.7 fixed point byte of a light */
static s8 dir_byte(f32 v)
{
    return (s8)(pp_f2i_s32(v * 128.0f < 127.0f ? v * 128.0f : 127.0f) & 255);
}

void pp_gfx_lookat_build(GuLookAt *l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
    f32 len;
    f32 xRight;
    f32 yRight;
    f32 zRight;
    f32 xLook;
    f32 yLook;
    f32 zLook;

    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;
    len = -pp_inv_sqrt_clamped((xLook * xLook + yLook * yLook) + zLook * zLook);
    xLook = xLook * len;
    yLook = yLook * len;
    zLook = zLook * len;
    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = pp_inv_sqrt_clamped((xRight * xRight + yRight * yRight) + zRight * zRight);
    xRight = xRight * len;
    yRight = yRight * len;
    zRight = zRight * len;
    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    l->l[0].dir[0] = dir_byte(xRight);
    l->l[0].dir[1] = dir_byte(yRight);
    l->l[0].dir[2] = dir_byte(zRight);
    l->l[1].dir[0] = dir_byte(xUp);
    l->l[1].dir[1] = dir_byte(yUp);
    l->l[1].dir[2] = dir_byte(zUp);
    l->l[0].col[0] = 0;
    l->l[0].col[1] = 0;
    l->l[0].col[2] = 0;
    l->l[0].pad1 = 0;
    l->l[0].colc[0] = 0;
    l->l[0].colc[1] = 0;
    l->l[0].colc[2] = 0;
    l->l[0].pad2 = 0;
    l->l[1].col[0] = 0;
    l->l[1].col[1] = 128;
    l->l[1].col[2] = 0;
    l->l[1].pad1 = 0;
    l->l[1].colc[0] = 0;
    l->l[1].colc[1] = 128;
}

/* reciprocal square root with a lower bound on the argument */
static f32 pp_inv_sqrt_clamped(f32 value)
{
    if (value < 0.0001f)
        value = 0.0001f;
    return 1.0f / sqrtf(value);
}
