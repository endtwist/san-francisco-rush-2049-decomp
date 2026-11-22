/*
 * vec3_inv_len — reciprocal length of a 3D float vector.
 *
 * Returns 1 / sqrt(x^2 + y^2 + z^2) with the sum floored at the constant at
 * 0x80123888, so a zero vector does not divide by zero.
 *
 * ROM: 0x8008B424 (80 bytes)
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

f32 pp_vec3_inv_len(const f32 *v);

/* 1 / length of the vector v[0..2], the squared length floored at the constant vec3_inv_len_n.min_length_sq. */
f32 pp_vec3_inv_len(const f32 *v)
{
    f32 sum = (v[0] * v[0] + v[1] * v[1]) + v[2] * v[2];
    if (sum < vec3_inv_len_n.min_length_sq)
        sum = vec3_inv_len_n.min_length_sq;
    return 1.0f / sqrtf(sum);
}
