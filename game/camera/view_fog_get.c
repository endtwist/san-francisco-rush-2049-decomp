/*
 * view_fog_get — reads a view's fog settings.
 *
 * Copies the fog range (near_clip, far_clip) and the fog colour (red, green, blue, alpha) of view_projections[view] to six output pointers.
 *
 * ROM: 0x800A7428 (88 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view)
{
    ViewDesc *v = &view_projections[ARRAY_IDX(view, 4)];
    *near_clip = v->near_clip;
    *far_clip = v->far_clip;
    *red = v->red;
    *green = v->green;
    *blue = v->blue;
    *alpha = v->alpha;
}
