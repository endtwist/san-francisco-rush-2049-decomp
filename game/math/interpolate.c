/*
 * interpolate — linear blend of two float arrays by a parameter inside a range.
 *
 * Computes k = (t - lo) / (hi - lo) (k = hi - lo when the range is empty, so a zero
 * range gives k = 0), then writes out[i] = a[i] + (b[i] - a[i]) * k for n floats.
 * t is not clamped.
 *
 * ROM: 0x800CFDEC (136 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk_buf.h"

void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out);

/* interpolate @ 0x800CFDEC */
void interpolate(const f32 *a, const f32 *b, s16 n, f32 lo, f32 hi, f32 t, f32 *out)
{
    f32 k;
    s16 i;
    k = hi - lo;
    if (hi != lo) {
        k = (t - lo) / k;
    }
    for (i = 0; i < n; i++) {
        out[i] = (b[i] - a[i]) * k + a[i];
    }
}
