/*
 * native_bound.h -- the bounds check of the address-audit rule for converted race and modes code.
 *
 * A native array has the length the state model gives it (cars 6, players 4, ...); the emulated code ran past it into the
 * next block. nb_idx returns the index when it is in 0..n-1 and stops the game thread (pp_fault) otherwise, so an index
 * that left its table is a fault and not a write into a neighbouring global.
 */
#ifndef RACE_NATIVE_BOUND_H
#define RACE_NATIVE_BOUND_H
#include "pp_rt.h"

static inline s32 nb_idx(s32 i, s32 n)
{
    if ((u32)i >= (u32)n)
        pp_fault("native array index out of range", 0);
    return i;
}
#endif
