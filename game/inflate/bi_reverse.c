/*
 * bi_reverse — reverses the low len bits of a code.
 *
 * Library: zlib bi_reverse (trees.c). Used to turn canonical Huffman codes
 * into the LSB-first order deflate transmits.
 *
 * ROM: 0x800A8F38 (44 bytes)
 */
#include "pp_rt.h"

u32 pp_bi_reverse(u32 code, s32 len);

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

PPRet pp_thunk_bi_reverse(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_bi_reverse(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_bi_reverse = { "bi_reverse", 0x800A8F38u, "ii", 'i', 32, pp_thunk_bi_reverse, 'g' };
