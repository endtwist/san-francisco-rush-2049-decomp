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
