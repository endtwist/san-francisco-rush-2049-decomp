/*
 * code_bits_read — reads bits from the circuit-code bit stream.
 *
 * Reads `arg1` bits (at most 32), least significant bit first, from the
 * buffer at 0x8012E618 at the cursor 0x801170F4, stores them as a word
 * through `arg0` and advances the cursor. Returns 1 on success and 0,
 * leaving the destination untouched, when more than 32 bits are asked for or
 * fewer than that remain before the stream length at 0x801170EC.
 *
 * Native: the destination is a word the caller owns (a frame cell or a global word): the function gets a u32 pointer, the thunk reads
 * the word first and writes it back. The bit buffer is code_bit_buffer.data (32 bytes): a cursor past it is a fault (the original read
 * whatever lay there).
 *
 * ROM: 0x800DC57C (172 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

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
