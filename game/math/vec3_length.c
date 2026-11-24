/*
 * vec3_length — length of a 3-vector.
 *
 * Returns sqrtf(x*x + y*y + z*z) of the three floats at `v`.
 *
 * ROM: 0x8008B3C8 (92 bytes)
 */
#include <math.h>
#include "native/types.h"

f32 pp_vec3_length(const f32 *v);

/* Euclidean length of the vector v[0..2]. */
f32 pp_vec3_length(const f32 *v)
{
    return sqrtf((v[0] * v[0] + v[1] * v[1]) + v[2] * v[2]);
}
