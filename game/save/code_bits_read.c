/*
 * code_bits_read — reads bits from the circuit-code bit stream.
 *
 * Reads `count` bits (at most 32), least significant bit first, from the bit buffer at the cursor, stores them as a word through
 * `dest` and advances the cursor. Returns 1 on success and 0, leaving the destination untouched, when more than 32 bits are asked
 * for or fewer remain in the stream. A cursor past the 32-byte buffer is a fault.
 *
 * ROM: 0x800DC57C (172 bytes)
 */
#include "native/types.h"

s32 pp_code_bits_read(u32 *dest, u32 count);

s32 pp_code_bits_read(u32 *dest, u32 count)
{
    u16 i;

    if (count > 32) {
        return 0;
    }
    if (code_bits.data_bits < code_bits.cursor + count) {
        return 0;
    }
    *dest = 0;
    for (i = 0; i < count; i++, code_bits.cursor++) {
        u32 byte = (u32)(code_bits.cursor >> 3);

        if (byte >= sizeof code_bit_buffer.data) {
            pp_fault("code_bits_read: cursor outside the bit buffer", code_bits.cursor);
        }
        *dest |= (u32)(((code_bit_buffer.data[byte] >> (code_bits.cursor & 7)) & 1) << (i & 31));
    }
    return 1;
}
