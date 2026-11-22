/*
 * gen_codes — zlib gen_codes: assign canonical Huffman codes.
 *
 * From the per-length counts in bl_count it derives the first code of each
 * length (next_code), then gives every symbol 0..max_code with a non-zero
 * length the next code of that length, stored bit-reversed (bi_reverse, in
 * deflate_native.h).
 *
 * ROM: 0x800A8F64 (240 bytes)  gen_codes
 * ROM: 0x800A8F38 (44 bytes)  bi_reverse
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"
#include "native/nat_thunk.h"

void gen_codes(ct_data_s *tree, s32 max_code, const u16 *bl_count);

/* gen_codes @ 0x800A8F64 */
void gen_codes(ct_data_s *tree, s32 max_code, const u16 *bl_count)
{
    u16 next_code[16] = { 0 };
    u16 code = 0;
    s32 bits;
    s32 n;

    for (bits = 1; bits <= 15; bits++)
        next_code[bits] = code = (u16)((code + bl_count[bits - 1]) << 1);

    for (n = 0; n <= max_code; n++) {
        s32 len = ct_len(tree[n]);

        if (len == 0)
            continue;
        ct_code(tree[n]) = (u16)bi_reverse(next_code[len]++, len);
    }
}
