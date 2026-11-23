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
#include "native/types.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"
#include "../audio/nat_frame.h"
void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);

void view_screen_point_unproject(s32 view, const s16 *screen, const View *cam, f32 depth, f32 *out);

/* view_screen_point_unproject @ 0x800A6094. The view descriptor members (view_projections, the names of the model are placeholders): invx is the x scale,
 * invy the y scale, w and h the projection factors, nearz and farz the screen centre. */
void view_screen_point_unproject(s32 view, const s16 *screen, const View *cam, f32 depth, f32 *out)
{
    const ViewDesc *desc = &NAT_AT(view_projections, view);
    f32 x = (((f32)(s32)screen[0] - desc->nearz) * depth) / (desc->invx * desc->w);
    f32 point[3];
    f32 world[3];
    f32 y = ((desc->farz - (f32)(s32)screen[1]) * depth) / (desc->invy * desc->h);

    if (mirror_b.mirrored)
        x = -x;
    if (mirror_a) {
        x = -x;
        y = -y;
    }
    point[0] = x;
    point[1] = y;
    point[2] = depth;
    vec3_mul_mat3(point, world, cam->orientation);
    out[0] = world[0] + cam->eye[0];
    out[1] = world[1] + cam->eye[1];
    out[2] = world[2] + cam->eye[2];
}
