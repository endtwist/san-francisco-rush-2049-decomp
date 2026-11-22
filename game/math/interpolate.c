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

PPRet pp_thunk_interpolate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    s16 n = (s16)a[2].v.i;
    unsigned nw = n > 0 ? (unsigned)n : 0u;
    f32 va[NAT_THUNK_BUF_WORDS], vb[NAT_THUNK_BUF_WORDS], out[NAT_THUNK_BUF_WORDS], out0[NAT_THUNK_BUF_WORDS];
    nat_words_get(a[0].v.i, va, nw);
    nat_words_get(a[1].v.i, vb, nw);
    nat_words_get(a[6].v.i, out, nw);
    memcpy(out0, out, nw * sizeof(f32));
    interpolate(va, vb, n, a[3].v.f, a[4].v.f, a[5].v.f, out);
    nat_words_put(a[6].v.i, out, out0, nw);
    return r;
}
const PPPortInfo pp_info_interpolate = { "interpolate", 0x800CFDECu, "iiifffi", 'v', 32, pp_thunk_interpolate, 'g' };
