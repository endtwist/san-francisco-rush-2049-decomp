/*
 * code_bits_read — reads bits from the circuit-code bit stream.
 *
 * Reads `arg1` bits (at most 32), least significant bit first, from the
 * buffer at 0x8012E618 at the cursor 0x801170F4, stores them as a word
 * through `arg0` and advances the cursor. Returns 1 on success and 0,
 * leaving the destination untouched, when more than 32 bits are asked for or
 * fewer than that remain before the stream length at 0x801170EC.
 *
 * ROM: 0x800DC57C (172 bytes)
 */
#include "pp_rt.h"
#include "state.h"

s32 pp_code_bits_read(u32 arg0, u32 arg1);

s32 pp_code_bits_read(u32 arg0, u32 arg1)
{
    {
        u16 i;
        if (arg1 > 32)
            {
                return 0;
            }
        if (LD(code_bits.data_bits) < LD(code_bits.cursor) + arg1)
            {
                return 0;
            }
        pp_st_s32(arg0, 0);
        for (i = 0; i < arg1; i++, ({ u32 _t1 = 0x801170F4u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }))
            {
                pp_st_s32(arg0, pp_ld_s32(arg0) | (((pp_ld_u8(0x8012E618u + (u32)(LD(code_bits.cursor) >> 3) * 1u) >> (LD(code_bits.cursor) & 7 & 31)) & 1) << (i & 31)));
            }
        return 1;
    }
}

PPRet pp_thunk_code_bits_read(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_code_bits_read(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_code_bits_read = { "code_bits_read", 0x800DC57Cu, "ii", 'i', 32, pp_thunk_code_bits_read, 'g' };
