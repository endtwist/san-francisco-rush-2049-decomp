/*
 * gfx_lookat_build — builds a 4x4 look-at matrix from an eye, a target and an up vector.
 *
 * Normalises the look direction (inv_sqrt_clamped is a reciprocal square root
 * with a lower bound), forms the right and up vectors by cross products and
 * writes the matrix into l, as libultra's guLookAtF does.
 *
 * ROM: 0x8009C5E0 (784 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/gu_types.h"
#include "native/nat_thunk.h"

void pp_gfx_lookat_build(GuLookAt *l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
static f32 pp_inv_sqrt_clamped(f32 value);

/* a direction component as the signed 1.7 fixed point byte of a light */
static s8 dir_byte(f32 v)
{
    return (s8)(pp_f2i_s32(v * 128.0f < 127.0f ? v * 128.0f : 127.0f) & 255);
}

/* gfx_lookat_build @ 0x8009C5E0 */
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

PPRet pp_thunk_gfx_lookat_build(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    GuLookAt la;
    u32 i;

    for (i = 0; i < sizeof la; i++)                 /* the 32 bytes at l, as the image has them */
        ((u8 *)&la)[i] = nt_rd8(a[0].v.i + i);
    pp_gfx_lookat_build(&la, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f);
    for (i = 0; i < sizeof la; i++)
        nt_wr8(a[0].v.i + i, ((u8 *)&la)[i]);
    return r;
}
const PPPortInfo pp_info_gfx_lookat_build = { "gfx_lookat_build", 0x8009C5E0u, "ifffffffff", 'v', 32, pp_thunk_gfx_lookat_build, 'g' };

static /* inv_sqrt_clamped @ 0x8008B3F4 */
f32 pp_inv_sqrt_clamped(f32 value)
{
    if (value < 0.0001f)
        value = 0.0001f;
    return 1.0f / sqrtf(value);
}
