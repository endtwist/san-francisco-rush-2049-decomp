/*
 * vec2_normalize — normalises a 2D float vector in place and returns its length.
 *
 * For a zero-length vector it stores (1, 0) instead and returns 0.
 *
 * ROM: 0x800BDD90 (108 bytes)
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

f32 pp_vec2_normalize(f32 *v);

/* Scales the vector v[0..1] to unit length in place and returns its length; a zero vector becomes (1, 0). */
f32 pp_vec2_normalize(f32 *v)
{
    f32 y = v[1];
    f32 x = v[0];
    f32 length = sqrtf(y * y + x * x);
    if (length != 0.0f) {
        f32 inverse_length = 1.0f / length;
        v[0] = x * inverse_length;
        v[1] = y * inverse_length;
    } else {
        v[1] = 0.0f;
        v[0] = 1.0f;
    }
    return length;
}
