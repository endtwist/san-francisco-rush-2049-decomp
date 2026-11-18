/*
 * nat_idx.h -- the bound check of the audit rules (PTR_ARITH, OUT_OF_RECORD) for a converted function: NAT_IDX(i, n) is i
 * after checking 0 <= i < n (a debug-build assertion; i is evaluated once). The audit asks for the check at every index of a
 * native array that the original left unchecked; the check is not a branch of the game.
 */
#ifndef NAT_IDX_H
#define NAT_IDX_H
#include <assert.h>

static inline long nat_idx_check(long i, long n)
{
    assert(i >= 0 && i < n);
    (void)n;
    return i;
}
#define NAT_IDX(i, n) nat_idx_check((long)(i), (long)(n))
#endif
