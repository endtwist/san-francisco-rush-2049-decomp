/*
 * code_bits_write — appends bits to the circuit-code bit stream.
 *
 * Writes the low `nbits` bits of `value` (at most 32), least significant
 * bit first, into the buffer at 0x8012E618 at the cursor 0x801170F4 by
 * OR-ing them in, and advances the cursor. Returns 1 on success and 0,
 * writing nothing, when more than 32 bits are given or they would run
 * past the stream length at 0x801170EC.
 *
 * ROM: 0x800DC1AC (156 bytes)
 * Native: the bit buffer is code_bits_8012E618.data (32 bytes, heap_types.spec), the cursor code_bits.cursor; a byte past the buffer is a fault (NAT_AT).
 */
#include "pp_rt.h"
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
        u8 *byte = &NAT_AT(code_bits_8012E618.data, code_bits.cursor >> 3);

        *byte = (u8)(*byte | ((value & 1) << (code_bits.cursor & 7)));
    }
    return 1;
}

PPRet pp_thunk_code_bits_write(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_write(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_code_bits_write = { "code_bits_write", 0x800DC1ACu, "ii", 'i', 32, pp_thunk_code_bits_write, 'g' };
