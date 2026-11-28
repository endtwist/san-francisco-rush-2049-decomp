/*
 * array_idx.h -- the bound check of the address-audit rules (PTR_ARITH, OUT_OF_RECORD) for a converted function: an index into a
 * native array is tested before it is used. The original code indexed memory with a raw address and read or wrote whatever lay
 * there for an index outside the table; native code has no such neighbour, so an index outside [0, n) is a fault.
 *
 *   ARRAY_IDX(i, n)   i after checking 0 <= i < n (a debug-build assertion; i is evaluated once)   (lane c2-cars-ai-camera)
 *   array_idx(i, n)   i as u32 after the same test, trapping in every build                          (lane c2-frontend-3)
 */
#ifndef NATIVE_ARRAY_IDX_H
#define NATIVE_ARRAY_IDX_H
#include <assert.h>
#include "pp_rt.h"

static inline long array_idx_check(long i, long n)
{
    assert(i >= 0 && i < n);
    (void)n;
    return i;
}
#define ARRAY_IDX(i, n) array_idx_check((long)(i), (long)(n))

static inline u32 array_idx(s32 i, u32 n)
{
    if ((u32)i >= n) {
        __builtin_trap();
    }
    return (u32)i;
}

#endif
