/*
 * trk_seg_local — expresses a position in a road segment's local frame.
 *
 * Subtracts the segment origin from the position and multiplies the result by
 * the 3x3 basis (mat3_mul_vec3, a private copy of the ROM helper at 0x800A61B0
 * that treats the vector as a row against the matrix rows).
 *
 * ROM: 0x800ACB74 (80 bytes)  trk_seg_local
 * ROM: 0x800A61B0  mat3_mul_vec3
 */
#include "pp_rt.h"

void pp_trk_seg_local(u32 origin, u32 basis, u32 position, u32 out);
static void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2);

/* vector_diff_process @ 0x800ACB74 */
void pp_trk_seg_local(u32 origin, u32 basis, u32 position, u32 out)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(position + 0 * 4u) - pp_ld_f32(origin + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(position + 1 * 4u) - pp_ld_f32(origin + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(position + 2 * 4u) - pp_ld_f32(origin + 2 * 4u));
        pp_mat3_mul_vec3(_fp + 0, out, basis);
    }
}

PPRet pp_thunk_trk_seg_local(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_trk_seg_local(a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_trk_seg_local = { "trk_seg_local", 0x800ACB74u, "iiii", 'v', 32, pp_thunk_trk_seg_local, 'g' };

static /* mat3_mul_vec3 @ 0x800A61B0 */
void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 1 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 3 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 5 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 6 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 7 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}
