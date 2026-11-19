/*
 * mat3_turn_z — rotates a matrix's columns about z, in place (row-vector form).
 *
 * Skipped when |angle| is at most 0.001. Otherwise, for each row i, entries 0 and 1
 * are mixed by cos and sin (entry 0 becomes e0*cos - e1*sin, entry 1 becomes
 * e1*cos + e0*sin). It is the transposed counterpart of mat3_rotate_z, with a
 * wider dead zone.
 *
 * ROM: 0x800B5940 (168 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_idx.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"
#include "rom_calls.h"

#undef mat3_turn_z   /* rom_calls.h names every ROM function as a call macro; this file defines it */

void mat3_turn_z(f32 angle, f32 (*uv)[3]);

/* mat3_turn_z @ 0x800B5940 */
void mat3_turn_z(f32 angle, f32 (*uv)[3])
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
            ut = uv[i][0] * cost - uv[i][1] * sint;
            uv[i][1] = uv[i][1] * cost + uv[i][0] * sint;
            uv[i][0] = ut;
        }
    }
}

PPRet pp_thunk_mat3_turn_z(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[1].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_turn_z(a[0].v.f, m);
    nat_words_put(a[1].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_turn_z = { "mat3_turn_z", 0x800B5940u, "fi", 'v', 32, pp_thunk_mat3_turn_z, 'g' };
