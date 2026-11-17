/*
 * view_screen_point_unproject — converts a screen point to a world point at a given depth.
 *
 * view is the view index (descriptor at 0x8017A510, 72 bytes each), screen two
 * s16 pixel coordinates, cam the camera record and depth the distance along
 * the view axis. The point is un-projected through the view's centre, scale
 * and projection factors, mirrored in x when 0x80140A04 is set and in x and y
 * when 0x80151AD8 is set, rotated by the camera matrix and offset by the camera
 * position into out. Nothing is drawn; the name does not describe it.
 *
 * ROM: 0x800A6094 (284 bytes)
 */
#include "pp_rt.h"

void pp_view_screen_point_unproject(s32 view, u32 screen, u32 cam, f32 depth, u32 out);

/* view_screen_point_unproject @ 0x800A6094 */
void pp_view_screen_point_unproject(s32 view, u32 screen, u32 cam, f32 depth, u32 out)
{
    PP_FRAME(_fp, 24);
    {
        u32 v = 0x8017A510u;
        v += (u32)view * 72u;
        pp_st_f32(_fp + 12 + 0 * 4u, (((f32)(s32)pp_ld_s16(screen + 0 * 2u) - pp_ld_f32(v + 44 /*View.center_x*/)) * depth) / (pp_ld_f32(v + 28 /*View.scale_x*/) * pp_ld_f32(v + 36 /*View.proj_x*/)));
        pp_st_f32(_fp + 12 + 1 * 4u, ((pp_ld_f32(v + 48 /*View.center_y*/) - (f32)(s32)pp_ld_s16(screen + 1 * 2u)) * depth) / (pp_ld_f32(v + 32 /*View.scale_y*/) * pp_ld_f32(v + 40 /*View.proj_y*/)));
        pp_st_f32(_fp + 12 + 2 * 4u, depth);
        if (pp_ld_s8(0x80140A04u))
            {
                pp_st_f32(_fp + 12 + 0 * 4u, -pp_ld_f32(_fp + 12 + 0 * 4u));
            }
        if (pp_ld_s8(0x80151AD8u))
            {
                pp_st_f32(_fp + 12 + 0 * 4u, -pp_ld_f32(_fp + 12 + 0 * 4u));
                pp_st_f32(_fp + 12 + 1 * 4u, -pp_ld_f32(_fp + 12 + 1 * 4u));
            }
        pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(_fp + 12), pp_ai(_fp + 0), pp_ai(cam));
        pp_st_f32(out + 0 * 4u, pp_ld_f32(_fp + 0 + 0 * 4u) + pp_ld_f32(cam + 36 /*Camera.pos*/ + 0 * 4u));
        pp_st_f32(out + 1 * 4u, pp_ld_f32(_fp + 0 + 1 * 4u) + pp_ld_f32(cam + 36 /*Camera.pos*/ + 1 * 4u));
        pp_st_f32(out + 2 * 4u, pp_ld_f32(_fp + 0 + 2 * 4u) + pp_ld_f32(cam + 36 /*Camera.pos*/ + 2 * 4u));
    }
}

PPRet pp_thunk_view_screen_point_unproject(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_screen_point_unproject((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.f, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_view_screen_point_unproject = { "view_screen_point_unproject", 0x800A6094u, "iiifi", 'v', 32, pp_thunk_view_screen_point_unproject, 'g' };
