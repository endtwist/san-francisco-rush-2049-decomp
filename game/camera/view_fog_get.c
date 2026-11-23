/*
 * view_fog_get — reads a view's fog settings.
 *
 * Copies the fog range (s16 +64 and +66) and the fog RGBA (+68 to +71) of view
 * descriptor 0x8017A510 + i * 72 to six output pointers.
 *
 * ROM: 0x800A7428 (88 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"

void view_fog_get(u16 *near_clip, u16 *far_clip, u8 *red, u8 *green, u8 *blue, u8 *alpha, s32 view)
{
    ViewDesc *v = &view_projections[NAT_IDX(view, 4)];
    *near_clip = v->near_clip;
    *far_clip = v->far_clip;
    *red = v->red;
    *green = v->green;
    *blue = v->blue;
    *alpha = v->alpha;
}
