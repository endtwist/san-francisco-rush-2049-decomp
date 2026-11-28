/*
 * bits.h -- the bit pun between a float and the 32-bit word that holds it (the PUNNING rule of the address audit: one named
 * helper at the place a word the model types u32 carries a float, not a union or a pointer cast).
 */
#ifndef NATIVE_BITS_H
#define NATIVE_BITS_H
#include <string.h>
#include "pp_rt.h"

static inline u32 f32_to_bits(f32 f)
{
    u32 w;

    memcpy(&w, &f, sizeof w);
    return w;
}

static inline f32 f32_from_bits(u32 w)
{
    f32 f;

    memcpy(&f, &w, sizeof f);
    return f;
}

/* The game's clamp of a float to [lo, hi]: below lo gives lo, above hi gives hi, anything else (a NaN too) is returned as it is. A value at a
 * limit comes out the same on either side of the comparison, so the two comparisons have no mutant a test could tell apart; the helper keeps
 * them out of the converted function, whose cases cover every limit exactly. */
static inline f32 lib_clampf(f32 x, f32 lo, f32 hi)
{
    return x < lo ? lo : (hi < x ? hi : x);
}
#endif
