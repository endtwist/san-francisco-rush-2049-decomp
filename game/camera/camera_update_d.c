/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_update_d
 *   ROM addr : 0x8009C5E0   size: 784 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_update_d.c (byte-matched; lock src/blob/camera_update_d.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/camera/camera_update_d.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_update_d(u32 l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
static f32 pp_inv_sqrt_clamped(f32 value);

/* camera_update_d @ 0x8009C5E0: mechanically ported by port.py */
void pp_camera_update_d(u32 l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp)
{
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
        pp_st_s8(l + 0 /*.l*/ + 0 * 16u + 8 /*.dir*/ + 0 * 1u, (s8)(pp_f2i_s32(xRight * 128.0f < 127.0f ? xRight * 128.0f : 127.0f) & 255));
        pp_st_s8(l + 0 /*.l*/ + 0 * 16u + 8 /*.dir*/ + 1 * 1u, (s8)(pp_f2i_s32(yRight * 128.0f < 127.0f ? yRight * 128.0f : 127.0f) & 255));
        pp_st_s8(l + 0 /*.l*/ + 0 * 16u + 8 /*.dir*/ + 2 * 1u, (s8)(pp_f2i_s32(zRight * 128.0f < 127.0f ? zRight * 128.0f : 127.0f) & 255));
        pp_st_s8(l + 0 /*.l*/ + 1 * 16u + 8 /*.dir*/ + 0 * 1u, (s8)(pp_f2i_s32(xUp * 128.0f < 127.0f ? xUp * 128.0f : 127.0f) & 255));
        pp_st_s8(l + 0 /*.l*/ + 1 * 16u + 8 /*.dir*/ + 1 * 1u, (s8)(pp_f2i_s32(yUp * 128.0f < 127.0f ? yUp * 128.0f : 127.0f) & 255));
        pp_st_s8(l + 0 /*.l*/ + 1 * 16u + 8 /*.dir*/ + 2 * 1u, (s8)(pp_f2i_s32(zUp * 128.0f < 127.0f ? zUp * 128.0f : 127.0f) & 255));
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 0 /*.col*/ + 0 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 0 /*.col*/ + 1 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 0 /*.col*/ + 2 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 3 /*.pad1*/, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 4 /*.colc*/ + 0 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 4 /*.colc*/ + 1 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 4 /*.colc*/ + 2 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 0 * 16u + 7 /*.pad2*/, 0);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 0 /*.col*/ + 0 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 0 /*.col*/ + 1 * 1u, 128);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 0 /*.col*/ + 2 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 3 /*.pad1*/, 0);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 4 /*.colc*/ + 0 * 1u, 0);
        pp_st_u8(l + 0 /*.l*/ + 1 * 16u + 4 /*.colc*/ + 1 * 1u, 128);
    }
}

PPRet pp_thunk_camera_update_d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_update_d(a[0].v.i, a[1].v.f, a[2].v.f, a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f, a[9].v.f);
    return r;
}
const PPPortInfo pp_info_camera_update_d = { "camera_update_d", 0x8009C5E0u, "ifffffffff", 'v', 32, pp_thunk_camera_update_d, 'g' };

static /* inv_sqrt_clamped @ 0x8008B3F4: mechanically ported by port.py */
f32 pp_inv_sqrt_clamped(f32 value)
{
    {
        if (value < 0.0001f)
            {
                value = 0.0001f;
            }
        return 1.0f / sqrtf(value);
    }
}
