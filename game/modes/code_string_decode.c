/*
 * code_string_decode — decodes an entered code string into the code bit buffer and checks its checksum.
 *
 * Despite its name it has nothing to do with standings. It clears the bit buffer
 * (0x8012E618, length 0x801170E8), then turns each character of `str` into 5 bits through
 * the table at 0x80116FE8 and appends them (code_bits_write); a character that is not in
 * the table, or a string longer than the buffer, returns 0. It then sums the data bits
 * folded to the checksum width (code_bits_checksum) and compares that with the checksum
 * bits stored at the end of the code; returns 1 when they match, otherwise 0. The file holds
 * private copies of code_bits_checksum (ROM 0x800DC120) and code_bits_write (0x800DC1AC).
 *
 * ROM: 0x800DC248 (432 bytes)  code_string_decode
 * ROM: 0x800DC120 (140 bytes)  code_bits_checksum
 * ROM: 0x800DC1AC (156 bytes)  code_bits_write
 * Native: the bit buffer is code_bits_8012E618.data (32 bytes), the stream fields are code_bits.* (byte_count, data_bits, check_bits, cursor), the
 * character table is code_symbols_inverse[c].index (200 entries). The string is a `const u8 *` into a window of its bytes (native/nat_buf.h, built
 * by the thunk). A byte of the buffer past its 32 bytes, or a character at or above the 200 table entries, is a fault (NAT_AT): the original read
 * the words behind them.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_bounds.h"
#include "native/nat_buf.h"

s32 pp_code_string_decode(const u8 *str);
static s32 pp_code_bits_checksum(void);
static s32 pp_code_bits_write(u32 value, u32 nbits);

/* code_string_decode @ 0x800DC248 */
s32 pp_code_string_decode(const u8 *str)
{
    u16 i;
    u8 c;
    s32 v;
    s32 sum;
    s32 got;
    u16 pos;

    for (i = 0; i < code_bits.byte_count; i++) {
        NAT_AT(code_bits_8012E618.data, i) = 0;
    }
    code_bits.cursor = 0;
    code_bits.data_bits = (u16)(code_bits.data_bits + code_bits.check_bits);
    while ((c = *str) != 0) {
        v = NAT_AT(code_symbols_inverse, c).index;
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
        got = got | (((NAT_AT(code_bits_8012E618.data, pos >> 3) >> (pos & 7)) & 1) << (i & 31));
    }
    if (sum != got) {
        return 0;
    }
    code_bits.cursor = 0;
    return 1;
}

PPRet pp_thunk_code_string_decode(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    NatWin w;
    const u8 *str = nat_win_open(&w, a[0].v.i, NAT_WIN);
    r.i = (u32)pp_code_string_decode(str);
    nat_win_close(&w);
    return r;
}
const PPPortInfo pp_info_code_string_decode = { "code_string_decode", 0x800DC248u, "i", 'i', 32, pp_thunk_code_string_decode, 'g' };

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
        bit = (u32)(NAT_AT(code_bits_8012E618.data, i >> 3) & (1 << (i & 7)));
        i++;
        while (bit >= (u32)(1 << (code_bits.check_bits & 31))) {
            bit = bit >> (code_bits.check_bits & 31);
        }
        sum = (s32)((u32)sum + bit);
    }
    return sum;
}

/* code_bits_write @ 0x800DC1AC */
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
        u8 *byte = &NAT_AT(code_bits_8012E618.data, code_bits.cursor >> 3);

        *byte = (u8)(*byte | ((value & 1) << (code_bits.cursor & 7)));
    }
    return 1;
}
