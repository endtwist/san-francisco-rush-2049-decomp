/*
 * code_bits_checksum — checksum of the circuit-code bit stream.
 *
 * Returns 0 when the checksum width is 0. Otherwise it visits each data bit of the buffer; for every set bit it takes the bit's
 * weight within its byte (1 << (i & 7)), shifts it right by the width until it is below 1 << width, and adds the result to the sum.
 *
 * ROM: 0x800DC120 (140 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

s32 pp_code_bits_checksum(void);

s32 pp_code_bits_checksum(void)
{
    u32 bit;
    u32 i;
    s32 sum;

    if (code_bits.check_bits == 0) {
        return 0;
    }
    i = 0;
    sum = 0;
    while (i < code_bits.data_bits) {
        bit = (u32)(NAT_AT(code_bit_buffer.data, i >> 3) & (1 << (i & 7)));
        i++;
        while (bit >= (u32)(1 << (code_bits.check_bits & 31))) {
            bit = bit >> (code_bits.check_bits & 31);
        }
        sum = (s32)((u32)sum + bit);
    }
    return sum;
}
