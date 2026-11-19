/*
 * mat3_rotate_z — rotates a matrix about the z axis, in place.
 *
 * Skipped when |angle| is at most 0.0001. Otherwise, for each column, rows 0 and 1
 * are mixed by cos and sin of the angle (row 0 becomes row0*cos - row1*sin, row 1
 * becomes row1*cos + row0*sin).
 *
 * ROM: 0x8009EA68 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef mat3_rotate_z   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void mat3_rotate_z(f32 angle, f32 (*uv)[3]);

/* mat3_rotate_z @ 0x8009EA68 */
void mat3_rotate_z(f32 angle, f32 (*uv)[3])
{
    f32 ut;
    f32 sint;
    f32 cost;
    s32 i;
    if (angle < -0.0001f || angle > 0.0001f) {
        sint = rom_sinf(angle);
        cost = rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            ut = uv[0][i] * cost - uv[1][i] * sint;
            uv[1][i] = uv[1][i] * cost + uv[0][i] * sint;
            uv[0][i] = ut;
        }
    }
}

PPRet pp_thunk_mat3_rotate_z(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_rotate_z(a[0].v.f, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_rotate_z = { "mat3_rotate_z", 0x8009EA68u, "fi", 'v', 32, pp_thunk_mat3_rotate_z, 'g' };
