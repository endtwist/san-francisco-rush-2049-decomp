/*
 * code_string_decode — decodes an entered code string into the code bit buffer and checks its checksum.
 *
 * Despite its name it has nothing to do with standings. It clears the bit buffer (code_bit_buffer, length code_bits), then turns each character of
 * `str` into 5 bits through the table at code_symbols_inverse and appends them (code_bits_write); a character that is not in the table, or a string
 * longer than the buffer, returns 0. It then sums the data bits folded to the checksum width (code_bits_checksum) and compares that with the checksum
 * bits stored at the end of the code; returns 1 when they match, otherwise 0. The file holds private copies of code_bits_checksum  and
 * code_bits_write.
 *
 * ROM: 0x800DC248 (432 bytes)  code_string_decode
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 * ROM: 0x800DC1AC (156 bytes)  code_bits_write
 * Native: the bit buffer is code_bit_buffer.data, the stream fields are code_bits.* (byte_count, data_bits, check_bits, cursor), the character table
 * is code_symbols_inverse[c].index (200 entries). A byte of the buffer past its 32 bytes, or a character at or above the 200 table entries, is a
 * fault (ARRAY_AT): the original read the words behind them.
 */
#include "native/types.h"
#include "native/array_bounds.h"

s32 pp_code_string_decode(const u8 *str);
static s32 pp_code_bits_checksum(void);
static s32 pp_code_bits_write(u32 value, u32 nbits);

s32 pp_code_string_decode(const u8 *str)
{
    u16 i;
    u8 c;
    s32 v;
    s32 sum;
    s32 got;
    u16 pos;

    for (i = 0; i < code_bits.byte_count; i++) {
        ARRAY_AT(code_bit_buffer.data, i) = 0;
    }
    code_bits.cursor = 0;
    code_bits.data_bits = (u16)(code_bits.data_bits + code_bits.check_bits);
    while ((c = *str) != 0) {
        v = ARRAY_AT(code_symbols_inverse, c).index;
        str++;
        if (v == 255) {
            code_bits.data_bits = (u16)(code_bits.data_bits - code_bits.check_bits);
            return 0;
        }
        if (!pp_code_bits_write((u32)v, 5)) {
            code_bits.data_bits = (u16)(code_bits.data_bits - code_bits.check_bits);
            return 0;
        }
    }
    code_bits.data_bits = (u16)(code_bits.data_bits - code_bits.check_bits);
    sum = pp_code_bits_checksum() & ((1 << (code_bits.check_bits & 31)) - 1);
    got = 0;
    pos = code_bits.data_bits;
    for (i = 0; i < code_bits.check_bits; i++, pos = (u16)(pos + 1)) {
        got = got | (((ARRAY_AT(code_bit_buffer.data, pos >> 3) >> (pos & 7)) & 1) << (i & 31));
    }
    if (sum != got) {
        return 0;
    }
    code_bits.cursor = 0;
    return 1;
}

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
        bit = (u32)(ARRAY_AT(code_bit_buffer.data, i >> 3) & (1 << (i & 7)));
        i++;
        while (bit >= (u32)(1 << (code_bits.check_bits & 31))) {
            bit = bit >> (code_bits.check_bits & 31);
        }
        sum = (s32)((u32)sum + bit);
    }
    return sum;
}

static s32 pp_code_bits_write(u32 value, u32 nbits)
{
    u32 i;

    if (nbits > 32) {
        return 0;
    }
    if (code_bits.data_bits < code_bits.cursor + nbits) {
        return 0;
    }
    for (i = 0; i < nbits; code_bits.cursor++, value = value >> 1, i++) {
        u8 *byte = &ARRAY_AT(code_bit_buffer.data, code_bits.cursor >> 3);

        *byte = (u8)(*byte | ((value & 1) << (code_bits.cursor & 7)));
    }
    return 1;
}
