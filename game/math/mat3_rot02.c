/*
 * mat3_rot02 — rotates a matrix's rows 0 and 2 in place by a given sine and cosine.
 *
 * For each of the three columns it replaces (m[0][c], m[2][c]) with
 * (m[0][c]*cos + m[2][c]*sin, m[2][c]*cos - m[0][c]*sin): a rotation about the
 * y axis with the sine and cosine supplied by the caller.
 *
 * ROM: 0x800C40E8 (152 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_rot02(f32 sine, f32 cosine, f32 (*m)[3]);

/* mat3_rot02 @ 0x800C40E8 */
void mat3_rot02(f32 sine, f32 cosine, f32 (*m)[3])
{
    f32 result;
    s32 c;
    for (c = 0; c < 3; c++) {
        result = m[0][c] * cosine + m[2][c] * sine;
        m[2][c] = m[2][c] * cosine - m[0][c] * sine;
        m[0][c] = result;
    }
}
