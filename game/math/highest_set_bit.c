/*
 * highest_set_bit — index of the highest set bit of a word.
 *
 * Scans from bit 31 down and returns the first bit that is set in the argument.
 * It returns 0 both for an argument of 0 and for an argument whose only set bit
 * is bit 0.
 *
 * ROM: 0x800C8738 (60 bytes)
 */
#include "native/types.h"

s32 pp_highest_set_bit(s32 value);

s32 pp_highest_set_bit(s32 value)
{
    s32 bit;

    for (bit = 31; bit > 0; bit--) {
        if ((1u << bit) & (u32)value)
            return bit;
    }
    return 0;
}
