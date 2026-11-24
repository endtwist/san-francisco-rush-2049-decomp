/*
 * view_record_reset — resets one view record.
 *
 * The view index is the lowest set bit of the mask argument (3 if none of the
 * bits 0-2 is set). The record views[i] gets its player index, a zero eye position, a copy of the identity matrix as its orientation and a zero spring_save.
 *
 * ROM: 0x800B821C (172 bytes)
 */
#include "native/types.h"
void mat3_copy(const f32 *src, f32 *dst);

/* the identity matrix (constant data of the ROM) */
static const f32 identity[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

void pp_view_record_reset(s16 arg0);

void pp_view_record_reset(s16 arg0)
{
    s32 i;
    View *v;

    /* the lowest set bit of bits 0..2, else 3 */
    if (arg0 & 1)
        i = 0;
    else if (arg0 & 2)
        i = 1;
    else if (arg0 & 4)
        i = 2;
    else
        i = 3;
    v = &views[i];

    v->player = (s8)i;
    v->eye[0] = 0.0f;
    v->eye[1] = 0.0f;
    v->eye[2] = 0.0f;
    mat3_copy(identity, &v->orientation[0]);
    v->spring_save = 0.0f;
}
