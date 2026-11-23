/*
 * view_vec_clear — clears a view's camera vector.
 *
 * Zeroes the 12-byte vector 0x801526A8[view], which steady_move_cam also writes.
 *
 * ROM: 0x800F8E90 (56 bytes)
 */
#include "native/nat_idx.h"
#include "native/types.h"

void view_vec_clear(s16 view)
{
    vec_t *v = &vec[NAT_IDX(view, 4)];
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}
