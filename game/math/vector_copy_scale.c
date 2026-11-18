/*
 * vector_copy_scale — writes a vector scaled to unit length.
 *
 * dst = src * vec3_inv_len(src). arg0 is the source and arg1 the destination;
 * they may be the same vector.
 *
 * ROM: 0x8008B474 (80 bytes)
 * Native: two float[3] through the thunk's buffers (nat_buf.h); vec3_inv_len stays a registry call on the source address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "rom_calls.h"

void pp_vector_copy_scale(const f32 *src, f32 *dst);

/* Copies the vector src[0..2] to dst scaled to unit length (times vec3_inv_len of src). */
void pp_vector_copy_scale(const f32 *src, f32 *dst)
{
    f32 scale = vec3_inv_len(nat_map_n64(src));
    dst[0] = src[0] * scale;
    dst[1] = src[1] * scale;
    dst[2] = src[2] * scale;
}

PPRet pp_thunk_vector_copy_scale(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 *src = nb_load_f32(a[0].v.i, 3, NULL), *orig, *dst = nb_load_f32(a[1].v.i, 3, &orig);
    pp_vector_copy_scale(src, dst);
    nb_store_words(a[1].v.i, dst, orig, 3);
    nb_free(src); nb_free(dst); free(orig);
    return r;
}
const PPPortInfo pp_info_vector_copy_scale = { "vector_copy_scale", 0x8008B474u, "ii", 'v', 32, pp_thunk_vector_copy_scale, 'g' };
