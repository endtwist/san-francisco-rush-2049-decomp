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
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bits.h"
#include "native/nat_bounds.h"
#include "native/nat_view.h"
#include "../audio/nat_frame.h"
#include "rom_calls.h"
#undef view_screen_point_unproject   /* rom_calls.h names the registry call; this file defines the function */

void view_screen_point_unproject(s32 view, const s16 *screen, const View *cam, f32 depth, f32 *out);

/* The two vectors the rotation takes are frame slots of the ROM function (point at +12, world at +0 of a 24-byte frame): vec3_mul_mat3 is a call
 * through the registry, and its recorded call names those stack words. They become locals when the call is direct. */
#define FRAME_POINT(k) ((u32)(((pp_sp - 24u) & ~7u) + 12u + 4u * (k)))
#define FRAME_WORLD(k) ((u32)(((pp_sp - 24u) & ~7u) + 0u + 4u * (k)))

static void frame_put(u32 n64, f32 f)
{
    *nat_cell(n64) = nat_f32_bits(f);
}

static f32 frame_get(u32 n64)
{
    return nat_bits_f32(*nat_cell(n64));
}

/* view_screen_point_unproject @ 0x800A6094. The view descriptor members (arr_8017A510, the names of the model are placeholders): invx is the x scale,
 * invy the y scale (kept as the word the model types u32), w and h the projection factors, nearz and farz the screen centre. */
void view_screen_point_unproject(s32 view, const s16 *screen, const View *cam, f32 depth, f32 *out)
{
    const arr_8017A510_t *desc = &NAT_AT(arr_8017A510, view);
    f32 x = (((f32)(s32)screen[0] - desc->nearz) * depth) / (desc->invx * desc->w);
    f32 y = ((desc->farz - (f32)(s32)screen[1]) * depth) / (nat_bits_f32(desc->invy) * desc->h);

    if (mirror_b.unk_0_0)
        x = -x;
    if (mirror_a) {
        x = -x;
        y = -y;
    }
    frame_put(FRAME_POINT(0), x);
    frame_put(FRAME_POINT(1), y);
    frame_put(FRAME_POINT(2), depth);
    vec3_mul_mat3(FRAME_POINT(0), FRAME_WORLD(0), nat_map_n64(cam));
    out[0] = frame_get(FRAME_WORLD(0)) + cam->pos_24[0];
    out[1] = frame_get(FRAME_WORLD(1)) + cam->pos_24[1];
    out[2] = frame_get(FRAME_WORLD(2)) + cam->pos_24[2];
}

PPRet pp_thunk_view_screen_point_unproject(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 screen[2];
    f32 out[3];
    u32 w = nat_word_get(a[1].v.i);

    screen[0] = (s16)(w >> 16);
    screen[1] = (s16)w;
    nat_f32_in(out, a[4].v.i, 3);
    view_screen_point_unproject((s32)a[0].v.i, screen, (const View *)nat_ptr(a[2].v.i), a[3].v.f, out);
    nat_f32_out(out, a[4].v.i, 3);
    return r;
}
const PPPortInfo pp_info_view_screen_point_unproject = { "view_screen_point_unproject", 0x800A6094u, "iiifi", 'v', 32, pp_thunk_view_screen_point_unproject, 'g' };
