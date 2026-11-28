/*
 * view_setup — sets up a view descriptor.
 *
 * Sets view_projections[index] (bounds, zoom, fog), the viewport scale and translation, then the projection (view_projection_set). The descriptor
 * has typed viewport and clip-rectangle pointers (Vp16, Rect16); the global viewport takes the screen scale and translation as viewports[0] (two
 * s16 scale values, two s16 translate values).
 *
 * ROM: 0x800A5908 (312 bytes)
 */
#include "native/types.h"
#include "native/array_bounds.h"
void pp_fill_color_set(u16 color);
ViewDesc *view_projection_set(s32 idx, f32 fovx, f32 fovy, f32 width, f32 height, f32 nearz, f32 farz);

void view_setup(s32 index, Vp16 *first, Rect16 *bounds, f32 horizontal, f32 vertical, f32 width, f32 height, f32 near_plane, f32 far_plane)
{
    ViewDesc *d = &ARRAY_AT(view_projections, index);

    d->first = first;
    d->bounds = bounds;
    d->near = 2.5f;
    d->fog = 2000.0f;
    fog.value = 2000.0f;
    /* the global viewport (viewports[0]) takes the screen centre and scale of the last view set up */
    viewports[0].scale[0] = pp_f2i_s16(width * 2.0f);
    viewports[0].translate[0] = pp_f2i_s16(near_plane * 2.0f);
    viewports[0].scale[1] = pp_f2i_s16(height * 2.0f);
    viewports[0].translate[1] = pp_f2i_s16(far_plane * 2.0f);
    view_projection_set(index, horizontal, vertical, width, height, near_plane, far_plane);
    d->near_clip = 1000;
    d->far_clip = 999;
    d->red = 0;
    d->green = 0;
    d->blue = 0;
    d->alpha = 255;
    pp_fill_color_set((u16)(((d->red << 8) & 63488) | ((d->green << 3) & 1984) | ((d->blue >> 2) & 62) | (1 & 1)));
}
