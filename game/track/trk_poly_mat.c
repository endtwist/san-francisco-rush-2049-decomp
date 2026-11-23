/*
 * trk_poly_mat — converts a polygon's stored matrix to floats.
 *
 * Reads nine s16 values and writes them as floats multiplied by 1/16384
 * (6.1035156e-5).
 *
 * ROM: 0x800AD650 (228 bytes)
 */
#include "native/types.h"

void pp_trk_poly_mat(const s16 *frame, f32 *out);

/* frame is the polygon's 3x3 matrix (NlRoadPoly.frame), out the float matrix */
void pp_trk_poly_mat(const s16 *frame, f32 *out)
{
    s32 i;

    for (i = 0; i < 9; i++)
        out[i] = (f32)frame[i] * 6.1035156e-5f;
}
