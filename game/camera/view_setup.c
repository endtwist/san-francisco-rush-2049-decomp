/*
 * view_setup — sets up a view descriptor.
 *
 * Sets descriptor 0x8017A510[index] (bounds, zoom, fog), the viewport scale and
 * translation, then the projection (view_projection_set).
 *
 * Native: the descriptor is arr_8017A510[index] with its viewport and clip-rectangle pointers typed (Vp16, Rect16: spec); the
 * viewport words the original writes at 0x8011EA30 are viewports[0] (scale s16 x2, translate s16 x2). The projection routine and the fill
 * colour are still ports reached through the registry.
 *
 * ROM: 0x800A5908 (312 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#undef view_setup   /* rom_calls.h names the callers' macro; this file defines the function */
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
void pp_fill_color_set(u16 color);

void view_setup(s32 index, Vp16 *first, Rect16 *bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane);

/* view_setup @ 0x800A5908 */
void view_setup(s32 index, Vp16 *first, Rect16 *bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane)
{
    arr_8017A510_t *d = &arr_8017A510[NAT_IDX(index, 4)];

    d->first = first;
    d->bounds = bounds;
    d->near = 2.5f;
    d->fog = 2.0e3f;
    fog.value = 2.0e3f;
    /* the global viewport at 0x8011EA30 (viewports[0]) takes the screen centre and scale of the last view set up */
    viewports[0].scale[0] = pp_f2i_s16(width * (f32)2);
    viewports[0].translate[0] = pp_f2i_s16(near_plane * (f32)2);
    viewports[0].scale[1] = pp_f2i_s16(height * (f32)2);
    viewports[0].translate[1] = pp_f2i_s16(far_plane * (f32)2);
    view_projection_set(index, horizontal, vertical, width, height, near_plane, far_plane);
    d->near_clip = 1000;
    d->far_clip = 999;
    d->red = 0;
    d->green = 0;
    d->blue = 0;
    d->alpha = 255;
    pp_fill_color_set((u16)(((d->red << 8) & 63488) | ((d->green << 3) & 1984) | ((d->blue >> 2) & 62) | (1 & 1)));
}

PPRet pp_thunk_view_setup(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    view_setup((s32)a[0].v.i, (Vp16 *)nat_map_host(a[1].v.i), (Rect16 *)nat_map_host(a[2].v.i), a[3].v.f, a[4].v.f, a[5].v.f, a[6].v.f, a[7].v.f, a[8].v.f);
    return r;
}
const PPPortInfo pp_info_view_setup = { "view_setup", 0x800A5908u, "iiiffffff", 'v', 32, pp_thunk_view_setup, 'g' };
