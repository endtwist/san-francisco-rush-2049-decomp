/*
 * trk_rot12 — rotates the last two rows of a 3x3 matrix.
 *
 * Arguments are a sine, a cosine and the matrix. For each column, row 1 becomes
 * row1 * cos - row2 * sin and row 2 becomes row2 * cos + row1 * sin.
 *
 * ROM: 0x800ACFF8 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_b6.h"

void trk_rot12(f32 sine, f32 cosine, f32 m[3][3]);

void trk_rot12(f32 sine, f32 cosine, f32 m[3][3])
{
    s32 c;

    for (c = 0; c < 3; c++) {
        f32 result = m[1][c] * cosine - m[2][c] * sine;
        m[2][c] = m[2][c] * cosine + m[1][c] * sine;
        m[1][c] = result;
    }
}

PPRet pp_thunk_trk_rot12(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 m[3][3];
        s32 i, j;
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                m[i][j] = nt_get_f32(a[2].v.i + 12u * (u32)i + 4u * (u32)j);
        trk_rot12(a[0].v.f, a[1].v.f, m);
        for (i = 0; i < 3; i++)
            for (j = 0; j < 3; j++)
                nt_put_f32(a[2].v.i + 12u * (u32)i + 4u * (u32)j, m[i][j]);
    }
    return r;
}
const PPPortInfo pp_info_trk_rot12 = { "trk_rot12", 0x800ACFF8u, "ffi", 'v', 32, pp_thunk_trk_rot12, 'g' };
