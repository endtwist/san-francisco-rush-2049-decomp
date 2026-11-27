/*
 * vec3_mul_mat3 -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The vector, the matrix and the result are read through the address accessors into local arrays and the result words the function changed are written
 * back through the accessors. When the result is the vector itself (the function reads the vector again for every column, after the earlier columns
 * were written) both are one local array.
 */
#include "../tools/native/harness/nat_thunk.h"

void vec3_mul_mat3(const f32 *vec, f32 *out, const f32 *mat);

static PPRet dc_thunk_vec3_mul_mat3(const PPArg *a)
{
    PPRet r;
    f32 vec[3], out[3], mat[9];
    f32 *result = out;
    u32 before[3];
    u32 i;

    memset(&r, 0, sizeof r);
    for (i = 0; i < 3; i++)
        vec[i] = nt_rdf(a[0].v.i + 4 * i);
    for (i = 0; i < 9; i++)
        mat[i] = nt_rdf(a[2].v.i + 4 * i);
    if (a[1].v.i == a[0].v.i)
        result = vec;
    else
        for (i = 0; i < 3; i++)
            out[i] = nt_rdf(a[1].v.i + 4 * i);
    for (i = 0; i < 3; i++)
        memcpy(&before[i], &result[i], 4);
    vec3_mul_mat3(vec, result, mat);
    for (i = 0; i < 3; i++) {
        u32 now;
        memcpy(&now, &result[i], 4);
        if (now != before[i])
            nt_wr32(a[1].v.i + 4 * i, now);
    }
    return r;
}
const PPPortInfo dc_info_vec3_mul_mat3 = { "vec3_mul_mat3", 0x8009E820u, "iii", 'v', 32, dc_thunk_vec3_mul_mat3, 'g' };
