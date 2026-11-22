/*
 * salNormalizeVector — MusyX: scales a 3-float vector to unit length in
 * place and returns its original length. There is no guard for a zero
 * vector.
 *
 * ROM: 0x80024C9C (104 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"

f32 pp_salNormalizeVector(f32 *vec);

/* salNormalizeVector @ 0x80024C9C: scales a 3-vector to length 1 and returns the old length (a zero vector divides by zero: NaN / inf, as the original) */
f32 pp_salNormalizeVector(f32 *vec)
{
    f32 length;
    length = sqrtf((vec[0] * vec[0] + vec[1] * vec[1]) + vec[2] * vec[2]);
    vec[0] = vec[0] / length;
    vec[1] = vec[1] / length;
    vec[2] = vec[2] / length;
    return length;
}
