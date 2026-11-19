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

PPRet pp_thunk_gen_codes(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    u32 bl = a[2].v.i;

    /* bl_count of a deflate state (build_tree's call) sits at +2848: the state record makes the trees members of it; _tr_init's
     * static call passes a local array of the caller's frame and a global tree */
    if (!NT_IS_STACK(bl))
        nat_obj_at(NAT_SID_internal_state, bl - 2848u);
    gen_codes((ct_data_s *)nat_ptr(a[0].v.i), (s32)a[1].v.i, (const u16 *)nat_ptr(bl));
    return r;
}
const PPPortInfo pp_info_gen_codes = { "gen_codes", 0x800A8F64u, "iii", 'v', 32, pp_thunk_gen_codes, 'g' };
