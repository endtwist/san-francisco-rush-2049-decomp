/*
 * salApplyMatrix — MusyX: transforms a 3-float vector.
 *
 * out = 3x3 matrix * in + translation, where the matrix is nine floats
 * followed by the three-float translation at offset 36.
 *
 * ROM: 0x80024BF0 (172 bytes)
 */
#include <math.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_view.h"
#include "native/nat_idx.h"

void pp_salApplyMatrix(const f32 *mat, const f32 *in, f32 *out);

/* salApplyMatrix @ 0x80024BF0: out = M * in + t for a 3x3 matrix m[row][column] followed by the translation t[3] (12 floats); each output component is
 * written before the next is computed, so out may be in (the original reads `in` again after writing out) */
void pp_salApplyMatrix(const f32 *mat, const f32 *in, f32 *out)
{
    s32 row;
    for (row = 0; row < 3; row++)
        out[row] = ((mat[row * 3 + 0] * in[0] + mat[row * 3 + 1] * in[1]) + mat[row * 3 + 2] * in[2]) + mat[9 + row];
}

PPRet pp_thunk_salApplyMatrix(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 a_mat = a[0].v.i, a_in = a[1].v.i, a_out = a[2].v.i;
    f32 mat[12], in[3], out[3];
    f32 *o = out;
    nat_f32_in(mat, a_mat, 12);
    nat_f32_in(in, a_in, 3);
    if (a_out == a_in) o = in; else nat_f32_in(out, a_out, 3);
    pp_salApplyMatrix(mat, in, o);
    nat_f32_out(o, a_out, 3);
    return r;
}
const PPPortInfo pp_info_salApplyMatrix = { "salApplyMatrix", 0x80024BF0u, "iii", 'v', 32, pp_thunk_salApplyMatrix, 'g' };
