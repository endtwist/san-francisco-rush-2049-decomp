/*
 * vec3_normalize — normalises a 3D float vector in place and returns its length.
 *
 * A vector no longer than the constant at 0x8012394C is left unchanged and 0 is
 * returned. The file holds a private sqrt-of-sum-of-squares helper.
 *
 * ROM: 0x8008E0B8 (140 bytes)  vec3_normalize
 * ROM: 0x8008E098 (32 bytes)  vec3_length_xyz
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_nb.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_nb.h"

f32 pp_vec3_normalize(f32 *v);

/* sqrtf(x*x + y*y + z*z) (vec3_length_xyz @ 0x8008E098) */
static f32 vec3_length_xyz(f32 x, f32 y, f32 z)
{
    return sqrtf((x * x + y * y) + z * z);
}

/* Scales the vector v[0..2] to unit length in place and returns its length; a vector no longer than vec3_normalize_min_length is left as it is (returns 0). */
f32 pp_vec3_normalize(f32 *v)
{
    f32 length = vec3_length_xyz(v[0], v[1], v[2]);
    f32 inverse_length;
    if (length <= vec3_normalize_min_length)
        return 0.0f;
    inverse_length = 1.0f / length;
    v[0] = v[0] * inverse_length;
    v[1] = v[1] * inverse_length;
    v[2] = v[2] * inverse_length;
    return length;
}

PPRet pp_thunk_vec3_normalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *orig, *v = nb_load_f32(a[0].v.i, 3, &orig);
    r.f = pp_vec3_normalize(v);
    nb_store_words(a[0].v.i, v, orig, 3);
    nb_free(v); free(orig);
    return r;
}
const PPPortInfo pp_info_vec3_normalize = { "vec3_normalize", 0x8008E0B8u, "i", 'f', 32, pp_thunk_vec3_normalize, 'g' };
