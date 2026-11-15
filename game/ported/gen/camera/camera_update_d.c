/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : camera_update_d
 *   ROM addr : 0x8009C5E0   size: 784 bytes   image: game (0x80086A50)
 *   subsystem: camera
 *   source   : SFRush2049-decomp/src/blob/camera_update_d.c (byte-matched; lock src/blob/camera_update_d.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/camera_update_d.c (see docs/058). */
#include "pp_rt.h"

void pp_camera_update_d(u32 l, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
static f32 pp_func_8008B3F4(f32 value);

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
        (xLook = (f32)((xAt - xEye)));
        (yLook = (f32)((yAt - yEye)));
        (zLook = (f32)((zAt - zEye)));
        (len = (f32)((-pp_func_8008B3F4((((xLook * xLook) + (yLook * yLook)) + (zLook * zLook))))));
        (xLook = (f32)((f32)xLook * (f32)(len)));
        (yLook = (f32)((f32)yLook * (f32)(len)));
        (zLook = (f32)((f32)zLook * (f32)(len)));
        (xRight = (f32)(((yUp * zLook) - (zUp * yLook))));
        (yRight = (f32)(((zUp * xLook) - (xUp * zLook))));
        (zRight = (f32)(((xUp * yLook) - (yUp * xLook))));
        (len = (f32)(pp_func_8008B3F4((((xRight * xRight) + (yRight * yRight)) + (zRight * zRight)))));
        (xRight = (f32)((f32)xRight * (f32)(len)));
        (yRight = (f32)((f32)yRight * (f32)(len)));
        (zRight = (f32)((f32)zRight * (f32)(len)));
        (xUp = (f32)(((yLook * zRight) - (zLook * yRight))));
        (yUp = (f32)(((zLook * xRight) - (xLook * zRight))));
        (zUp = (f32)(((xLook * yRight) - (yLook * xRight))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 8 /*.dir*/) + (u32)(0) * 1u), ((s8)(((pp_f2i_s32((((((((xRight * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((xRight * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 8 /*.dir*/) + (u32)(1) * 1u), ((s8)(((pp_f2i_s32((((((((yRight * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((yRight * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 8 /*.dir*/) + (u32)(2) * 1u), ((s8)(((pp_f2i_s32((((((((zRight * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((zRight * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 8 /*.dir*/) + (u32)(0) * 1u), ((s8)(((pp_f2i_s32((((((((xUp * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((xUp * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 8 /*.dir*/) + (u32)(1) * 1u), ((s8)(((pp_f2i_s32((((((((yUp * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((yUp * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_s8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 8 /*.dir*/) + (u32)(2) * 1u), ((s8)(((pp_f2i_s32((((((((zUp * 0x1.0000000000000p+7f))) < (0x1.fc00000000000p+6f))) ? (((zUp * 0x1.0000000000000p+7f))) : (0x1.fc00000000000p+6f)))) & 255)))));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 0 /*.col*/) + (u32)(0) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 0 /*.col*/) + (u32)(1) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 0 /*.col*/) + (u32)(2) * 1u), ((u8)(0)));
        pp_st_u8((((l + 0 /*.l*/) + (u32)(0) * 16u) + 3 /*.pad1*/), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 4 /*.colc*/) + (u32)(0) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 4 /*.colc*/) + (u32)(1) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(0) * 16u) + 4 /*.colc*/) + (u32)(2) * 1u), ((u8)(0)));
        pp_st_u8((((l + 0 /*.l*/) + (u32)(0) * 16u) + 7 /*.pad2*/), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 0 /*.col*/) + (u32)(0) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 0 /*.col*/) + (u32)(1) * 1u), ((u8)(128)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 0 /*.col*/) + (u32)(2) * 1u), ((u8)(0)));
        pp_st_u8((((l + 0 /*.l*/) + (u32)(1) * 16u) + 3 /*.pad1*/), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 4 /*.colc*/) + (u32)(0) * 1u), ((u8)(0)));
        pp_st_u8(((((l + 0 /*.l*/) + (u32)(1) * 16u) + 4 /*.colc*/) + (u32)(1) * 1u), ((u8)(128)));
    }
}

PPRet pp_thunk_camera_update_d(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_camera_update_d((u32)a[0].v.i, (f32)a[1].v.f, (f32)a[2].v.f, (f32)a[3].v.f, (f32)a[4].v.f, (f32)a[5].v.f, (f32)a[6].v.f, (f32)a[7].v.f, (f32)a[8].v.f, (f32)a[9].v.f);
    return r;
}
const PPPortInfo pp_info_camera_update_d = { "camera_update_d", 0x8009C5E0u, "ifffffffff", 'v', 32, pp_thunk_camera_update_d, 'g' };

static /* func_8008B3F4 @ 0x8008B3F4: mechanically ported by port.py */
f32 pp_func_8008B3F4(f32 value)
{
    {
        if ((value < 0x1.a36e2e0000000p-14f))
            {
                (value = (f32)(0x1.a36e2e0000000p-14f));
            }
        return (0x1.0000000000000p+0f / sqrtf(value));
    }
}
