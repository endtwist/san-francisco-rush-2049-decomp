/*
 * view_vec_clear — clears a view's camera vector.
 *
 * Zeroes the vector vec[view], which steady_move_cam also writes.
 *
 * ROM: 0x800F8E90 (56 bytes)
 */
#include "native/array_idx.h"
#include "native/types.h"

void view_vec_clear(s16 view)
{
    vec_t *v = &vec[ARRAY_IDX(view, 4)];
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
}
