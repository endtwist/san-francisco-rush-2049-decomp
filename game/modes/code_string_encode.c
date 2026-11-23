/*
 * code_string_encode — finishes the code bit buffer with its checksum and writes it out as a text code.
 *
 * Despite its name it awards no trophy. It appends the checksum (code_bits_checksum) to
 * the end of the bit buffer at 0x8012E618, then reads the buffer five bits at a time and
 * writes one character per group to `out` through the character table whose pointer is at
 * code_symbols, ending with a zero byte. It is the inverse of code_string_decode.
 * The file holds a private copy of code_bits_checksum (ROM code_bits_checksum).
 *
 * ROM: 0x800DC3F8 (388 bytes)  code_string_encode
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 * Native: the bit buffer is code_bit_buffer.data (32 bytes), the stream fields are code_bits.*, the character table is the byte run code_symbols.chars
 * points at (the thunk makes it a view of the table's 32 bytes). `out` is a `u8 *` into a window of the caller's buffer (native/nat_buf.h, built by the
 * thunk). A bit index past the 32 bytes of the buffer, or a symbol index past the 32 bytes of the table, is a fault (nat_index).
 */
#include "native/types.h"
#include "native/nat_bounds.h"

void pp_code_string_encode(u8 *out);
static s32 pp_code_bits_checksum(void);

/* code_bits_checksum @ 0x800DC120 */
static s32 pp_code_bits_checksum(void)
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

/* code_string_encode @ 0x800DC3F8 */
void pp_code_string_encode(u8 *out)
{
    u32 sum;
    u16 i;
    u16 j;
    u16 n;
    u16 total;
    u16 k;
    u8 acc;

    sum = (u32)pp_code_bits_checksum();
    i = code_bits.data_bits;
    for (j = 0; j < code_bits.check_bits; j++, i++, sum = sum >> 1) {
        u8 *byte = &NAT_AT(code_bit_buffer.data, i >> 3);
        s32 b = i & 7;

        *byte = (u8)(*byte & ~(1 << (b & 31)));
        *byte = (u8)(*byte | ((sum & 1) << (b & 31)));
    }
    total = (u16)(code_bits.data_bits + code_bits.check_bits);
    n = 0;
    i = 0;
    k = 0;
    acc = 0;
    for (; i < total; i++) {
        acc = (u8)(acc | (((NAT_AT(code_bit_buffer.data, i >> 3) >> (i & 7)) & 1) << (k & 31)));
        if (k == 4) {
            out[n++] = code_symbols.chars[nat_index(acc, 32, __LINE__)];
            acc = 0;
            k = 0;
        } else {
            k++;
        }
    }
    if (k != 0) {
        out[n++] = code_symbols.chars[nat_index(acc, 32, __LINE__)];
    }
    out[n] = 0;
}
