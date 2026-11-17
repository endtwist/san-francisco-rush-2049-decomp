/*
 * gen_codes — zlib gen_codes: assign canonical Huffman codes.
 *
 * From the per-length counts in bl_count it derives the first code of each
 * length (next_code, kept in a 32-byte stack frame), then gives every symbol
 * 0..max_code with a non-zero length the next code of that length, stored
 * bit-reversed. The static helper bi_reverse reverses the low `len` bits of
 * a code.
 *
 * ROM: 0x800A8F64 (240 bytes)  gen_codes
 * ROM: 0x800A8F38 (44 bytes)  bi_reverse
 */
#include "pp_rt.h"

void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count);
static u32 pp_bi_reverse(u32 code, s32 len);

void pp_gen_codes(u32 tree, s32 max_code, u32 bl_count)
{
    PP_FRAME(_fp, 32);
    {
        u16 code = 0;
        s32 bits;
        s32 n;
        for (bits = 1; bits <= 15; bits++)
            {
                pp_st_u16(_fp + 0 + (u32)bits * 2u, code = (u16)((code + pp_ld_u16(bl_count + (u32)(bits - 1) * 2u)) << 1));
            }
        ;
        ;
        for (n = 0; n <= max_code; n++)
            {
                s32 len = pp_ld_u16(tree + (u32)n * 4u + 2 /*ct_data_s.dl*/ + 0 /*.len*/);
                if (len == 0)
                    continue;
                pp_st_u16(tree + (u32)n * 4u + 0 /*ct_data_s.fc*/ + 0 /*.code*/, (u16)pp_bi_reverse(({ u32 _t1 = _fp + 0 + (u32)len * 2u; u16 _o = pp_ld_u16(_t1); u16 _n = (u16)(_o + 1); pp_st_u16(_t1, _n); _o; }), len));
                ;
            }
    }
}

PPRet pp_thunk_gen_codes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gen_codes(a[0].v.i, (s32)a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_gen_codes = { "gen_codes", 0x800A8F64u, "iii", 'v', 32, pp_thunk_gen_codes, 'g' };

static
u32 pp_bi_reverse(u32 code, s32 len)
{
    {
        u32 res = 0;
        do
            {
                res = res | (code & 1);
                code = code >> 1, res = res << 1;
            }
        while (--len > 0);
        return res >> 1;
    }
}
