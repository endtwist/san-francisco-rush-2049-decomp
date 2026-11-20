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
 * the word first and writes it back. The bit buffer is code_bits_8012E618.data (32 bytes): a cursor past it is a fault (the original read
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

        if (byte >= sizeof code_bits_8012E618.data) {
            pp_fault("code_bits_read: cursor outside the bit buffer", code_bits.cursor);
        }
        *dest |= (u32)(((code_bits_8012E618.data[byte] >> (code_bits.cursor & 7)) & 1) << (i & 31));
    }
    return 1;
}

PPRet pp_thunk_code_bits_read(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 word = nt_rd32(a[0].v.i);

    r.i = (u32)pp_code_bits_read(&word, a[1].v.i);
    nt_wr32(a[0].v.i, word);
    return r;
}
const PPPortInfo pp_info_code_bits_read = { "code_bits_read", 0x800DC57Cu, "ii", 'i', 32, pp_thunk_code_bits_read, 'g' };
