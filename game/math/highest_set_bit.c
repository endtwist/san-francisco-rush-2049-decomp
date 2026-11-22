/*
 * highest_set_bit — index of the highest set bit of a word.
 *
 * Scans from bit 31 down and returns the first bit that is set in the argument.
 * It returns 0 both for an argument of 0 and for an argument whose only set bit
 * is bit 0.
 *
 * ROM: 0x800C8738 (60 bytes)
 */
#include "pp_rt.h"

s32 pp_highest_set_bit(s32 arg0);

/* highest_set_bit @ 0x800C8738 */
s32 pp_highest_set_bit(s32 arg0)
{
    s32 bit = 31;

    for (;;) {
        if ((1 << (bit & 31)) & arg0)
            return bit;
        bit = (bit - 1) & 255;
        if (bit == 0)
            return 0;
    }
}
