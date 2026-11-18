/*
 * fPathInterp — interpolates the road surface position and frame inside a road segment.
 *
 * Takes a flag, a segment index idx (the next segment is idx + 1, wrapping at
 * the count in the road header at [0x801526F0]), the query position, and
 * outputs the interpolated position and a 3x3 frame. trk_seg_local subtracts a
 * segment origin from the position and rotates it by the segment's basis;
 * mat3_mul_vec3 is the 3x3 matrix times vector helper both use.
 *
 * ROM: 0x800ACC18 (992 bytes)  fPathInterp
 * ROM: 0x800ACB74  trk_seg_local
 * ROM: 0x800A61B0  mat3_mul_vec3
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

static void pp_trk_seg_local(u32 origin, u32 basis, u32 position, u32 out);
static void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2);
void pp_fPathInterp(s32 arg0, u16 idx, u32 pos, u32 outPos, u32 outMat);

static /* vector_diff_process @ 0x800ACB74 */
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

static /* mat3_mul_vec3 @ 0x800A61B0 */
void pp_mat3_mul_vec3(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 1 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 3 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 5 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 6 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 7 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
    }
}

/* traction_control @ 0x800ACC18 */
void pp_fPathInterp(s32 arg0, u16 idx, u32 pos, u32 outPos, u32 outMat)
{
    PP_FRAME(_fp, 112);
    {
        s32 next;
        u32 r0;
        u32 r1;
        f32 u;
        f32 v;
        s32 i;
        f32 h0;
        f32 h1;
        f32 h;
        f32 len;
        f32 uu;
        f32 off;
        next = idx + 1 < pp_ld_u16(pp_ld_u32(0x801526F0u)) ? idx + 1 : 0;
        r0 = LD(g_segs) + idx * 132u;
        r1 = LD(g_segs) + (u32)next * 132u;
        pp_trk_seg_local(r0 + 0 /*.pos*/, r0 + 12 /*.uvs*/ + 0 * 12u, pos, _fp + 96);
        len = pp_ld_f32(_fp + 96 + 0 * 4u) * (LDR(heap_80097798_351456, r0, skew1) - LDR(heap_80097798_351456, r0, skew0)) + LDR(heap_80097798_351456, r0, len0);
        u = (pp_ld_f32(_fp + 96 + 2 * 4u) - pp_ld_f32(_fp + 96 + 0 * 4u) * LDR(heap_80097798_351456, r0, skew0)) / len;
        if (pp_ld_f32(_fp + 96 + 0 * 4u) > 0.0f)
            {
                v = (pp_ld_f32(_fp + 96 + 0 * 4u) / (pp_ld_f32(_fp + 96 + 2 * 4u) * LDR(heap_80097798_351456, r0, w_r1) + LDR(heap_80097798_351456, r0, w_r0))) * 0.5f + 0.5f;
            }
        else
            {
                v = (pp_ld_f32(_fp + 96 + 0 * 4u) / (pp_ld_f32(_fp + 96 + 2 * 4u) * LDR(heap_80097798_351456, r0, w_l1) + LDR(heap_80097798_351456, r0, w_l0))) * -0.5f + 0.5f;
            }
        trk_lerp3(r0 + 60 /*.fwdL*/, r0 + 72 /*.fwdR*/, v, _fp + 0);
        trk_lerp3(r1 + 60 /*.fwdL*/, r1 + 72 /*.fwdR*/, v, _fp + 12);
        trk_lerp3(_fp + 0, _fp + 12, u, _fp + 48);
        trk_lerp3(r0 + 48 /*.right*/, r1 + 48 /*.right*/, u, _fp + 24);
        pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) * pp_ld_f32(_fp + 24 + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u) * pp_ld_f32(_fp + 24 + 1 * 4u));
        pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) * pp_ld_f32(_fp + 24 + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u) * pp_ld_f32(_fp + 24 + 2 * 4u));
        pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) * pp_ld_f32(_fp + 24 + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u) * pp_ld_f32(_fp + 24 + 0 * 4u));
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(outMat + 0 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 24 + (u32)i * 4u));
                pp_st_f32(outMat + 1 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 36 + (u32)i * 4u));
                pp_st_f32(outMat + 2 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + (u32)i * 4u));
            }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 60 + (u32)i * 4u, pp_ld_f32(r0 + 0 /*.pos*/ + (u32)i * 4u) + pp_ld_f32(r0 + 48 /*.right*/ + (u32)i * 4u) * ((v - 0.5f) * LDR(heap_80097798_351456, r0, half_width)));
            }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 72 + (u32)i * 4u, pp_ld_f32(r1 + 0 /*.pos*/ + (u32)i * 4u) + pp_ld_f32(r1 + 48 /*.right*/ + (u32)i * 4u) * ((v - 0.5f) * LDR(heap_80097798_351456, r1, half_width)));
            }
        trk_lerp3(_fp + 60, _fp + 72, u, _fp + 84);
        h0 = LDR(heap_80097798_351456, r0, h_l) + (LDR(heap_80097798_351456, r0, h_r) - LDR(heap_80097798_351456, r0, h_l)) * v;
        h1 = -(LDR(heap_80097798_351456, r1, h_l) + (LDR(heap_80097798_351456, r1, h_r) - LDR(heap_80097798_351456, r1, h_l)) * v);
        uu = u * u;
        off = (((u * uu) * (h0 + h1) - uu * ((h0 + h0) + h1)) + u * h0) * len;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 84 + (u32)i * 4u, pp_ld_f32(_fp + 84 + (u32)i * 4u) - off * pp_ld_f32(outMat + 1 * 12u + (u32)i * 4u));
            }
        pp_trk_seg_local(_fp + 84, outMat + 0 * 12u, pos, outPos);
    }
}

PPRet pp_thunk_fPathInterp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_fPathInterp((s32)a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_fPathInterp = { "fPathInterp", 0x800ACC18u, "iiiii", 'v', 32, pp_thunk_fPathInterp, 'g' };
