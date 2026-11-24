/*
 * trk_lerp3 — blends two 3-float vectors.
 *
 * out[i] = a[i] * (1 - t) + b[i] * t for the three components.
 *
 * ROM: 0x800ACBC4 (84 bytes)
 */
#include "native/types.h"

void trk_lerp3(const f32 a[3], const f32 b[3], f32 t, f32 out[3]);

void trk_lerp3(const f32 a[3], const f32 b[3], f32 t, f32 out[3])
{
    f32 c = 1.0f - t;

    out[0] = a[0] * c + b[0] * t;
    out[1] = a[1] * c + b[1] * t;
    out[2] = a[2] * c + b[2] * t;
}
