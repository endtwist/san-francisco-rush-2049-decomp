/*
 * xform_alloc — allocates a transform record from the pool.
 *
 * Takes the next 48-byte transform record from the pool at 0x8015F740. The
 * count at 0x80156BAC is incremented first and used as the index, and the
 * high-water mark 0x80156BD0 follows it. The record's position (+36..+44) is
 * zeroed and the 36-byte identity matrix at 0x8011418C is copied into it
 * (through 0x8008D6B0). Returns the record's address.
 *
 * Native form: xform_pool[] of Xform (spec), the index is bound-checked (the pool has 131 records, the highest index the sessions reach is 130), the matrix is a copy
 * of the identity matrix.
 *
 * ROM: 0x800A7D6C (132 bytes)
 */
#include "native/types.h"
#include "native/nat_idx.h"

Xform *pp_xform_alloc(void);

/* the identity matrix the transform starts with (the ROM's c_identity: 1 0 0 / 0 1 0 / 0 0 1) */
static const f32 identity_matrix[9] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };

Xform *pp_xform_alloc(void)
{
    Xform *e;
    s32 over;
    xform_count = xform_count + 1;
    over = xform_count - xform_peak;            /* the high-water mark follows the count */
    if (over > 0)
        xform_peak = xform_peak + over;
    e = xform_pool + NAT_IDX(xform_count, 131);
    e->pos_x = 0.0f;
    e->pos_y = 0.0f;
    e->pos_z = 0.0f;
    memcpy(e->m, identity_matrix, sizeof identity_matrix);
    return e;
}
