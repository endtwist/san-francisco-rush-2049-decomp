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
 */
#include "pp_rt.h"
#include "state.h"
#include "records.h"

s32 pp_code_bits_write(u32 value, u32 nbits);

s32 pp_code_bits_write(u32 value, u32 nbits)
{
    {
        s32 i;
        if (nbits > 32)
            return 0;
        if (LD(code_bits.data_bits) < LD(code_bits.cursor) + nbits)
            return 0;
        for (i = 0; (u32)i < nbits; ({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), value = value >> 1, i++)
            {
                ({ u32 _t2 = 0x8012E618u + (u32)(LD(code_bits.cursor) >> 3) * 1u; STR(Route_x, _t2, bits, (u8)(LDR(Route_x, _t2, bits) | ((value & 1) << (LD(code_bits.cursor) & 7 & 31)))); });
            }
        return 1;
    }
}

PPRet pp_thunk_code_bits_write(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_write(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_code_bits_write = { "code_bits_write", 0x800DC1ACu, "ii", 'i', 32, pp_thunk_code_bits_write, 'g' };
