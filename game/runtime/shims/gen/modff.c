/*
 * modff — libm modff: splits a float into integer and fractional parts.
 *
 * Host copy of the byte-matched C, running on the RDRAM mirror, for the routine at 0x80002A64. The
 * integer part is stored through the pointer argument and the fraction is returned.
 *
 * ROM: 0x80002A64  modff (libm)
 * Native: the integer part goes through a float pointer; the thunk writes it to the caller's word (nat_buf.h).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"

f32 pp_modff(f32 input, f32 *ip);

/* Splits `input` into its fractional part (returned) and its integer part (stored in *ip), both with the sign of the input; |input| >= 2^23 is all integer. */
f32 pp_modff(f32 input, f32 *ip)
{
    f32 ax;
    f32 t;
    f32 x = input;
    ax = x > 0.0f ? x : -x;
    if (ax >= 8388608.0f) {
        *ip = x;
        return 0.0f;
    } else {
        t = ax + 8388608.0f;
        t = t - 8388608.0f;
        if (ax < t)
            t = t - 1.0f;
        if (!(t > 0.0f))
            t = -t;
    }
    if (x - t == 1.0f)
        t = t + 1.0f;
    if (x >= 0.0f) {
        *ip = t;
        return x - t;
    } else {
        *ip = -t;
        return x + t;
    }
}

PPRet pp_thunk_modff(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    f32 integer_part = 0.0f;
    r.f = pp_modff(a[0].v.f, &integer_part);
    nb_put_f32(a[1].v.i, integer_part);
    return r;
}
const PPPortInfo pp_info_modff = { "modff", 0x80002A64u, "fi", 'f', 32, pp_thunk_modff, 'g' };
