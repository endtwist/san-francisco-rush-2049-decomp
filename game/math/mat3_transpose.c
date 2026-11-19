/*
 * mat3_transpose — transposes a 3x3 float matrix in place.
 *
 * Swaps entries (0,1)/(1,0), (0,2)/(2,0) and (1,2)/(2,1).
 *
 * ROM: 0x800C0828 (52 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void mat3_transpose(f32 (*a)[3]);

/* mat3_transpose @ 0x800C0828 */
void mat3_transpose(f32 (*a)[3])
{
    f32 t;
    t = a[0][1];
    a[0][1] = a[1][0];
    a[1][0] = t;
    t = a[0][2];
    a[0][2] = a[2][0];
    a[2][0] = t;
    t = a[1][2];
    a[1][2] = a[2][1];
    a[2][1] = t;
}

PPRet pp_thunk_mat3_transpose(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    f32 m[3][3], m0[3][3];
    nat_words_get(a[0].v.i, m, 9);
    memcpy(m0, m, sizeof m0);
    mat3_transpose(m);
    nat_words_put(a[0].v.i, m, m0, 9);
    return r;
}
const PPPortInfo pp_info_mat3_transpose = { "mat3_transpose", 0x800C0828u, "i", 'v', 32, pp_thunk_mat3_transpose, 'g' };
