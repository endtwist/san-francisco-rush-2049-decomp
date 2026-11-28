/*
 * array_bounds.h -- element i of a native array, as the original's indexed access names it.
 *
 * ARRAY_AT(arr, i) is arr[i] for an index inside the array. The original forms the address base + i * stride with no bound, so an index past the array
 * reads and writes what lies there; ARRAY_AT hands such an index to overrun_at (overrun.h), which gives the element of the array's type at that
 * place in the original (the object there, a heap view, or an overrun view of the bytes). An array with no place in the original is a fault (pp_fault
 * "native array index out of range", with the line of the access). The index is evaluated once; the original's address arithmetic is 32-bit, so the
 * index past the array is taken modulo 2^32 (a negative index names the bytes in front of the array).
 */
#ifndef NATIVE_ARRAY_BOUNDS_H
#define NATIVE_ARRAY_BOUNDS_H
#include "pp_rt.h"
#include "native/overrun.h"

#define ARRAY_AT(arr, i) (*({                                                                                                     \
    _Static_assert(!__builtin_types_compatible_p(__typeof__(arr), __typeof__(&(arr)[0])), "ARRAY_AT takes an array, not a pointer"); \
    __typeof__(&(arr)[0]) array_at_first_ = (arr);                                                                            \
    long long array_at_index_ = (long long)(i);                                                                               \
    (unsigned long long)array_at_index_ < sizeof(arr) / sizeof((arr)[0])   /* one compare: a negative index is past the end */      \
        ? array_at_first_ + array_at_index_                                                                                     \
        : (__typeof__(array_at_first_))overrun_at(array_at_first_, sizeof *array_at_first_, (u32)array_at_index_, __LINE__); }))

/* ARRAY_AT_RUN(first, n, i): element i of a run of n values that starts at `first` and that the original lays out as one array (consecutive members of a
 * record, which the source asserts are consecutive): first[i] inside the run, past it the element the original's address names (overrun.h) */
#define ARRAY_AT_RUN(first, n, i) (*({                                                                                            \
    __typeof__(&(first)[0]) array_run_first_ = (first);                                                                       \
    long long array_run_index_ = (long long)(i);                                                                              \
    (unsigned long long)array_run_index_ < (unsigned long long)(n)                                                            \
        ? array_run_first_ + array_run_index_                                                                                   \
        : (__typeof__(array_run_first_))overrun_at(array_run_first_, sizeof *array_run_first_, (u32)array_run_index_, __LINE__); }))

/* i after checking 0 <= i < n: a fault outside (an index that guards no array access of its own, a switch over it) */
static inline unsigned array_index(long long i, unsigned long long n, unsigned line)
{
    if (i < 0 || (unsigned long long)i >= n) pp_fault("native array index out of range", line);
    return (unsigned)i;
}

#endif
