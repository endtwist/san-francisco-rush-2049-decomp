/*
 * code_bits_write — appends bits to the circuit-code bit stream.
 *
 * Writes the low `nbits` bits of `value` (at most 32), least significant bit first, into the bit buffer at the cursor by OR-ing
 * them in, and advances the cursor. Returns 1 on success and 0, writing nothing, when more than 32 bits are given or they would
 * run past the stream's data bit count.
 *
 * ROM: 0x800DC1AC (156 bytes)
 */
#include "native/types.h"
#include "native/nat_bounds.h"

s32 pp_code_bits_write(u32 value, u32 nbits);

s32 pp_code_bits_write(u32 value, u32 nbits)
{
    u32 i;

    if (nbits > 32) {
        return 0;
    }
    if (code_bits.data_bits < code_bits.cursor + nbits) {
        return 0;
    }
    for (i = 0; i < nbits; code_bits.cursor++, value = value >> 1, i++) {
        u8 *byte = &NAT_AT(code_bit_buffer.data, code_bits.cursor >> 3);

        *byte = (u8)(*byte | ((value & 1) << (code_bits.cursor & 7)));
    }
    return 1;
}
