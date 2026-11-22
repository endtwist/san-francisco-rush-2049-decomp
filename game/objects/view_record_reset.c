/*
 * view_record_reset — resets one view record.
 *
 * The view index is the lowest set bit of the mask argument (3 if none of the
 * bits 0-2 is set). The record (152 bytes at 0x80150B70) gets its index byte
 * (+148), a zero position (+36..+44), a copy of the identity matrix at
 * 0x8011418C and a zero at +144.
 *
 * ROM: 0x800B821C (172 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
void mat3_copy(const f32 *src, f32 *dst);

/* the identity matrix the ROM keeps at 0x8011418C (constant data) */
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
    v->pos_24[0] = 0.0f;
    v->pos_24[1] = 0.0f;
    v->pos_24[2] = 0.0f;
    mat3_copy(identity, &v->rot_0[0]);
    v->spring_save = 0.0f;
}

PPRet pp_thunk_view_record_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_view_record_reset((s16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_view_record_reset = { "view_record_reset", 0x800B821Cu, "i", 'v', 32, pp_thunk_view_record_reset, 'g' };
