/*
 * code_bits_begin — starts a new circuit-code bit stream.
 *
 * `a` is the number of data bits and `b` the width of the checksum field. The first call (while code_bits.inverse_pending is set)
 * builds the inverse of the 32-symbol alphabet in code_symbols_inverse. Then the byte count (a + b + 7) / 8 is stored; the call
 * fails with 0 when it exceeds 32 or when b exceeds 32. Otherwise it clears that many bytes of the bit buffer, stores the data bit
 * count and the checksum width, rewinds the cursor and returns 1. A symbol code outside the 200-entry inverse table is a fault.
 *
 * ROM: 0x800DC628 (248 bytes)
 */
#include "native/types.h"

s32 pp_code_bits_begin(u32 a, u32 b);

s32 pp_code_bits_begin(u32 a, u32 b)
{
    s32 i;

    if (code_bits.inverse_pending) {
        code_bits.inverse_pending = 0;
        for (i = 0; i < 32; i++) {
            u8 symbol = code_symbols.chars[i];

            if (symbol >= 200) {
                pp_fault("code_bits_begin: symbol code outside the inverse table", symbol);
            }
            code_symbols_inverse[symbol].index = (u8)i;
        }
    }
    code_bits.byte_count = (u16)((a + b + 7) >> 3);
    if (code_bits.byte_count > 32) {
        return 0;
    }
    if (b > 32) {
        return 0;
    }
    for (i = 0; i < code_bits.byte_count; i++) {
        code_bit_buffer.data[i] = 0;
    }
    code_bits.data_bits = (u16)a;
    code_bits.check_bits = (u16)b;
    code_bits.cursor = 0;
    return 1;
}
