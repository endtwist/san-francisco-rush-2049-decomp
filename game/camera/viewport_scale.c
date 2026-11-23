/*
 * viewport_scale — scales every view's bounds by x and y.
 *
 * For each view descriptor (72 bytes at 0x8017A510, count in the byte 0x80146204)
 * the first and third bounds halfwords and the float fields +36 and +44 are
 * multiplied by x; the second and fourth halfwords and +40 and +48 by y.
 *
 * Native: the descriptors are view_projections[0..nviews), each one's clip rectangle the Rect16 its pointer holds (the bounds halfwords
 * +0 and +4 scaled by x, +2 and +6 by y); the floats +36/+44 and +40/+48 are the descriptor's w, nearz and h, farz. No session calls it.
 *
 * ROM: 0x800A7508 (808 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"

void viewport_scale(f32 x, f32 y);

/* viewport_scale @ 0x800A7508 */
void viewport_scale(f32 x, f32 y)
{
    s32 i;

    for (i = 0; i < nviews; i++) {
        ViewDesc *record = &view_projections[NAT_IDX(i, 4)];
        Rect16 *rect = record->bounds;

        rect->left = (s16)(u16)pp_f2i_u32((f32)(u32)(u16)rect->left * x);
        rect->right = (s16)(u16)pp_f2i_u32((f32)(u32)(u16)rect->right * x);
        record->w = record->w * x;
        record->nearz = record->nearz * x;
        rect->top = (s16)(u16)pp_f2i_u32((f32)(u32)(u16)rect->top * y);
        rect->bottom = (s16)(u16)pp_f2i_u32((f32)(u32)(u16)rect->bottom * y);
        record->h = record->h * y;
        record->farz = record->farz * y;
    }
}

PPRet pp_thunk_viewport_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    viewport_scale(a[0].v.f, a[1].v.f);
    return r;
}
const PPPortInfo pp_info_viewport_scale = { "viewport_scale", 0x800A7508u, "ff", 'v', 32, pp_thunk_viewport_scale, 'g' };
