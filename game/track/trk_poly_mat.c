/*
 * trk_poly_mat — converts a polygon's stored matrix to floats.
 *
 * Reads nine s16 values and writes them as floats multiplied by 1/16384
 * (6.1035156e-5).
 *
 * ROM: 0x800AD650 (228 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_thunk.h"

void pp_trk_poly_mat(const s16 *frame, f32 *out);

/* trk_poly_mat @ 0x800AD650: frame is the polygon's 3x3 matrix (NlRoadPoly.frame), out the float matrix */
void pp_trk_poly_mat(const s16 *frame, f32 *out)
{
    s32 i;

    for (i = 0; i < 9; i++)
        out[i] = (f32)frame[i] * 6.1035156e-5f;
}

PPRet pp_thunk_trk_poly_mat(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    s16 frame[9];
    struct { f32 m[9]; u32 canary; } out;      /* the canary after the matrix: a write past the ninth element is a fault */
    s32 i;

    for (i = 0; i < 9; i++)
        frame[i] = (s16)nt_rd16(a[0].v.i + 2 * i);
    out.canary = 0xC0FFEE11u;
    pp_trk_poly_mat(frame, out.m);
    if (out.canary != 0xC0FFEE11u)
        pp_fault("trk_poly_mat wrote past its 9-element output", 0);
    for (i = 0; i < 9; i++)
        nt_wrf(a[1].v.i + 4 * i, out.m[i]);
    return r;
}
const PPPortInfo pp_info_trk_poly_mat = { "trk_poly_mat", 0x800AD650u, "ii", 'v', 32, pp_thunk_trk_poly_mat, 'g' };
