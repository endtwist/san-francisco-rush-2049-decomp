/*
 * float_convert.h -- the unsigned float conversion of the original's compiler, shared by the text and results drawing.
 *
 * ROM: none (header)
 */
#ifndef FLOAT_CONVERT_H
#define FLOAT_CONVERT_H
#include "native/types.h"

/* float -> u32 the way the original converts: the value is truncated towards zero; a negative result gives 0xFFFFFFFF; a value of 2^31 or more is
 * converted again after subtracting 2^31 with bit 31 set in the result; anything else (out of range, NaN) gives 0xFFFFFFFF. */
static inline u32 f32_to_u32(f32 value)
{
    f32 rest;

    if (value > -2147483648.0f && value < 2147483648.0f) {
        s32 whole = (s32)value;

        return whole < 0 ? 0xFFFFFFFFu : (u32)whole;
    }
    rest = value - 2147483648.0f;
    if (rest > -2147483648.0f && rest < 2147483648.0f) {
        return (u32)(s32)rest | 0x80000000u;
    }
    return 0xFFFFFFFFu;
}

#endif
