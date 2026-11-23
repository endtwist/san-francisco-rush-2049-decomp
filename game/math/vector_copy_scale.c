/*
 * vector_copy_scale — writes a vector scaled to unit length.
 *
 * dst = src * vec3_inv_len(src). `src` is the source and `dst` the destination;
 * they may be the same vector.
 *
 * ROM: 0x8008B474 (80 bytes)
 *
 * dc-direct: 0x8008B424=math/vec3_inv_len.c
 */
#include "native/types.h"

f32 pp_vec3_inv_len(const f32 *v);
void pp_vector_copy_scale(const f32 *src, f32 *dst);

/* Copies the vector src[0..2] to dst scaled to unit length (times vec3_inv_len of src). */
void pp_vector_copy_scale(const f32 *src, f32 *dst)
{
    f32 scale = pp_vec3_inv_len(src);
    dst[0] = src[0] * scale;
    dst[1] = src[1] * scale;
    dst[2] = src[2] * scale;
}
