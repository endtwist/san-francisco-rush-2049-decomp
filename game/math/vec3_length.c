/*
 * vec3_length — length of a 3-vector.
 *
 * Returns sqrtf(x*x + y*y + z*z) of the three floats at v.
 *
 * ROM: 0x8008B3C8 (92 bytes)
 * Native: the vector is a float[3]; the thunk copies it into one (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

f32 pp_vec3_length(const f32 *v);

/* Euclidean length of the vector v[0..2]. */
f32 pp_vec3_length(const f32 *v)
{
    return sqrtf((v[0] * v[0] + v[1] * v[1]) + v[2] * v[2]);
}

PPRet pp_thunk_vec3_length(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *v = nb_load_f32(a[0].v.i, 3, NULL);
    r.f = pp_vec3_length(v);
    nb_free(v);
    return r;
}
const PPPortInfo pp_info_vec3_length = { "vec3_length", 0x8008B3C8u, "i", 'f', 32, pp_thunk_vec3_length, 'g' };
