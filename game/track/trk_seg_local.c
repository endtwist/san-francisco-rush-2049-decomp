/*
 * trk_seg_local — expresses a position in a road segment's local frame.
 *
 * Subtracts the segment origin from the position and multiplies the result by
 * the 3x3 basis (mat3_mul_vec3, a private copy of the ROM helper at 0x800A61B0
 * that treats the vector as a row against the matrix rows).
 *
 * out may be the same object as the position, the origin or the basis: the
 * difference is formed first and the three results are stored one after the
 * other, as the original does (the registry thunk passes one object for the
 * operands that share an address).
 *
 * ROM: 0x800ACB74 (80 bytes)  trk_seg_local
 * ROM: 0x800A61B0  mat3_mul_vec3
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_args.h"

void trk_seg_local(const f32 origin[3], const f32 basis[9], const f32 position[3], f32 out[3]);

/* mat3_mul_vec3 @ 0x800A61B0 */
static void mat3_mul_vec3_row(const f32 *vec, f32 *out, const f32 *mat)
{
    out[0] = (vec[0] * mat[0] + vec[1] * mat[1]) + vec[2] * mat[2];
    out[1] = (vec[0] * mat[3] + vec[1] * mat[4]) + vec[2] * mat[5];
    out[2] = (vec[0] * mat[6] + vec[1] * mat[7]) + vec[2] * mat[8];
}

void trk_seg_local(const f32 origin[3], const f32 basis[9], const f32 position[3], f32 out[3])
{
    f32 d[3];

    d[0] = position[0] - origin[0];
    d[1] = position[1] - origin[1];
    d[2] = position[2] - origin[2];
    mat3_mul_vec3_row(d, out, basis);
}

PPRet pp_thunk_trk_seg_local(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        f32 o[3], b[9], p[3], w[9];
        f32 *out = w;
        u32 ao = a[0].v.i, ab = a[1].v.i, ap = a[2].v.i, aw = a[3].v.i;

        nat_ld_f32v(ao, o, 3);
        nat_ld_f32v(ab, b, 9);
        nat_ld_f32v(ap, p, 3);
        nat_ld_f32v(aw, w, 3);
        if (aw == ab)
            out = b;                  /* out is one of the operands: one object */
        else if (aw == ap)
            out = p;
        else if (aw == ao)
            out = o;
        trk_seg_local(o, b, p, out);
        nat_st_f32v(aw, out, 3);
    }
    return r;
}
const PPPortInfo pp_info_trk_seg_local = { "trk_seg_local", 0x800ACB74u, "iiii", 'v', 32, pp_thunk_trk_seg_local, 'g' };
