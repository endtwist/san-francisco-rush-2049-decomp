/*
 * trk_rot01 — rotates the first two rows of a 3x3 matrix.
 *
 * Arguments are a sine, a cosine and the matrix. For each column, row 0 becomes
 * row0 * cos - row1 * sin and row 1 becomes row1 * cos + row0 * sin.
 *
 * ROM: 0x800AD090 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

void trk_rot01(f32 sine, f32 cosine, f32 m[3][3]);

void trk_rot01(f32 sine, f32 cosine, f32 m[3][3])
{
    s32 c;

    for (c = 0; c < 3; c++) {
        f32 result = m[0][c] * cosine - m[1][c] * sine;
        m[1][c] = m[1][c] * cosine + m[0][c] * sine;
        m[0][c] = result;
    }
}

PPRet pp_thunk_trk_rot01(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 m[3][3];
        s32 i, j;
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                m[i][j] = nt_get_f32(a[2].v.i + 12u * (u32)i + 4u * (u32)j);
        trk_rot01(a[0].v.f, a[1].v.f, m);
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                nt_put_f32(a[2].v.i + 12u * (u32)i + 4u * (u32)j, m[i][j]);
    }
    return r;
}
const PPPortInfo pp_info_trk_rot01 = { "trk_rot01", 0x800AD090u, "ffi", 'v', 32, pp_thunk_trk_rot01, 'g' };
