/*
 * nat_bounds.h -- the bound of an index into a native array (the audit rule for PTR_ARITH and OUT_OF_RECORD: test the bound,
 * with the real length, before the access). NAT_AT(cars, i) is cars[i] after the check; an index outside the array is a fault
 * (pp_fault), not a write into the next global. The check lives here so that the converted source reads as plain C.
 */
#ifndef NAT_BOUNDS_H
#define NAT_BOUNDS_H
#include "pp_rt.h"

static inline unsigned nat_index(long long i, unsigned long long n, unsigned line)
{
    if (i < 0 || (unsigned long long)i >= n) pp_fault("native array index out of range", line);
    return (unsigned)i;
}

#define NAT_AT(arr, i) (arr)[nat_index((i), sizeof(arr) / sizeof((arr)[0]), __LINE__)]

#endif
