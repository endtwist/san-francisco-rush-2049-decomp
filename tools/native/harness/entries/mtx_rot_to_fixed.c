/*
 * mtx_rot_to_fixed -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The matrix is three rows of four floats (the fourth of a row is not read), the output the 16 words of an RSP Mtx. Both are read through the
 * address accessors into local arrays (words as the game reads them, whatever width the model's members have over the buffer), the function runs on
 * the arrays and the output words it changed are written back through the accessors.
 */
#include "../tools/native/harness/nat_thunk.h"

void mtx_rot_to_fixed(const f32 *matrix, u32 *fixed);

static PPRet dc_thunk_mtx_rot_to_fixed(const PPArg *a)
{
    PPRet r;
    f32 matrix[12];
    u32 out[16], before[16];
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 12; i++)
        matrix[i] = nt_rdf(a[0].v.i + 4 * i);
    for (i = 0; i < 16; i++)
        before[i] = out[i] = nt_rd32(a[1].v.i + 4 * i);
    mtx_rot_to_fixed(matrix, out);
    for (i = 0; i < 16; i++)
        if (out[i] != before[i])
            nt_wr32(a[1].v.i + 4 * i, out[i]);
    return r;
}
const PPPortInfo dc_info_mtx_rot_to_fixed = { "mtx_rot_to_fixed", 0x8009E8B4u, "ii", 'v', 32, dc_thunk_mtx_rot_to_fixed, 'g' };
