/*
 * nat_idx.h -- the bound check of the address-audit rules (PTR_ARITH, OUT_OF_RECORD): an index into a native array is tested
 * before it is used. The original code indexed memory with a raw address and read or wrote whatever lay there for an index
 * outside the table; native code has no such neighbour, so an index outside [0, n) is a fault, not a silent access.
 *
 *   arr[nat_idx(i, 32)].field
 *
 * Lane S2-frontend-3 addition (shared, additive).
 */
#ifndef NAT_IDX_H
#define NAT_IDX_H
#include "pp_rt.h"

static inline u32 nat_idx(s32 i, u32 n)
{
    if ((u32)i >= n) {
        __builtin_trap();
    }
    return (u32)i;
}

#endif
