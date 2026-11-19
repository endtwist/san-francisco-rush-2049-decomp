/*
 * mat3_tilt_x — rotates a matrix's columns about x, in place (row-vector form).
 *
 * Skipped when |angle| is at most 0.001. Otherwise, for each row i, entries 1 and 2
 * are mixed by cos and sin (entry 1 becomes e1*cos - e2*sin, entry 2 becomes
 * e2*cos + e1*sin). It is the transposed counterpart of mat3_rotate_x, with a
 * wider dead zone.
 *
 * ROM: 0x800B5898 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef mat3_tilt_x   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void mat3_tilt_x(f32 angle, f32 (*uv)[3]);

/* mat3_tilt_x @ 0x800B5898 */
void mat3_tilt_x(f32 angle, f32 (*uv)[3])
{
    f32 ut;
    f32 sint;
    f32 cost;
    s32 i;
    if (angle < -0.001f || angle > 0.001f) {
        sint = rom_sinf(angle);
        cost = rom_cosf(angle);
        for (i = 0; i < 3; i++) {
            (void)NAT_IDX(i, 3);
            ut = uv[i][1] * cost - uv[i][2] * sint;
            uv[i][2] = uv[i][2] * cost + uv[i][1] * sint;
            uv[i][1] = ut;
        }
    }
}

PPRet pp_thunk_mat3_tilt_x(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_tilt_x(a[0].v.f, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_tilt_x = { "mat3_tilt_x", 0x800B5898u, "fi", 'v', 32, pp_thunk_mat3_tilt_x, 'g' };
