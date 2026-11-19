/*
 * nat_bits.h -- the bit pun between a float and the 32-bit word that holds it (the PUNNING rule of the address audit: one named
 * helper at the place a word the model types u32 carries a float, not a union or a pointer cast).
 */
#ifndef NAT_BITS_H
#define NAT_BITS_H
#include <string.h>
#include "pp_rt.h"

static inline u32 nat_f32_bits(f32 f)
{
    u32 w;

    memcpy(&w, &f, sizeof w);
    return w;
}

static inline f32 nat_bits_f32(u32 w)
{
    f32 f;

    memcpy(&f, &w, sizeof f);
    return f;
}
#endif
