/*
 * viewport_scale — scales every view's bounds by x and y.
 *
 * For each of the nviews view descriptors in view_projections the clip rectangle's left and right edges and the descriptor's w and nearz are
 * multiplied by x; the top and bottom edges and h and farz by y.
 *
 * ROM: 0x800A7508 (808 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void viewport_scale(f32 x, f32 y)
{
    s32 i;

    for (i = 0; i < nviews; i++) {
        ViewDesc *record = &view_projections[ARRAY_IDX(i, 4)];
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
