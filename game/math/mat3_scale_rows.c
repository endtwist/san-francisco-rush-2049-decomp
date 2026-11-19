/*
 * mat3_scale_rows — copies a 3x3 matrix, scaling each row by its own factor.
 *
 * Row 0 of `src` is multiplied by sx, row 1 by sy and row 2 by sz, and the result is
 * written to `dst`.
 *
 * ROM: 0x800FD754 (148 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_scale_rows(const f32 (*src)[3], f32 (*dst)[3], f32 sx, f32 sy, f32 sz);

/* mat3_scale_rows @ 0x800FD754 */
void mat3_scale_rows(const f32 (*src)[3], f32 (*dst)[3], f32 sx, f32 sy, f32 sz)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        dst[0][i] = src[0][i] * sx;
        dst[1][i] = src[1][i] * sy;
        dst[2][i] = src[2][i] * sz;
    }
}

PPRet pp_thunk_mat3_scale_rows(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 src[3][3], dst[3][3], dst0[3][3];
    nat_words_get(a[0].v.i, src, 9);
    nat_words_get(a[1].v.i, dst, 9);
    memcpy(dst0, dst, sizeof dst0);
    mat3_scale_rows((const f32 (*)[3])src, dst, a[2].v.f, a[3].v.f, a[4].v.f);
    nat_words_put(a[1].v.i, dst, dst0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_scale_rows = { "mat3_scale_rows", 0x800FD754u, "iifff", 'v', 32, pp_thunk_mat3_scale_rows, 'g' };
