/*
 * vec2_normalize — normalises a 2D float vector in place and returns its length.
 *
 * For a zero-length vector it stores (1, 0) instead and returns 0.
 *
 * ROM: 0x800BDD90 (108 bytes)
 * Native: float pointer to contiguous storage; the thunk copies the words into a buffer (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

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

PPRet pp_thunk_vec2_normalize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 *orig, *v = nb_load_f32(a[0].v.i, 2, &orig);
    r.f = pp_vec2_normalize(v);
    nb_store_words(a[0].v.i, v, orig, 2);
    nb_free(v); free(orig);
    return r;
}
const PPPortInfo pp_info_vec2_normalize = { "vec2_normalize", 0x800BDD90u, "i", 'f', 32, pp_thunk_vec2_normalize, 'g' };
