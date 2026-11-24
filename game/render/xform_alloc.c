/*
 * xform_alloc — allocates a transform record from the pool.
 *
 * Takes the next transform record from xform_pool. The count xform_count is incremented first and used as the index, and the high-water mark
 * xform_peak follows it. The record's position is zeroed and the identity matrix c_identity is copied into it (through mat3_copy). Returns the
 * record. The index is bound-checked (the pool has 131 records, the highest index the sessions reach is 130).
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
