/*
 * gen_bitlen — zlib gen_bitlen: compute Huffman code lengths from the heap.
 *
 * Walks the finished Huffman tree held in the deflate state's heap (from
 * heap_max upward) and stores each node's code length in the tree. Lengths
 * above the descriptor's max_length are clamped, and the resulting
 * over-subscription is repaired by moving codes to shorter or longer
 * lengths until the counts balance. Fills bl_count[] and adds the cost of
 * the coded data to opt_len (and to static_len when a static tree is
 * given), counting any extra bits.
 *
 * ROM: 0x800A9054 (568 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"

void gen_bitlen(internal_state *s, tree_desc_s *desc);

/* gen_bitlen @ 0x800A9054 */
void gen_bitlen(internal_state *s, tree_desc_s *desc)
{
    ct_data_s *tree = desc->dyn_tree;
    s32 max_code = desc->max_code;
    const static_tree_desc_s *sdesc = (const static_tree_desc_s *)desc->stat_desc;
    const ct_data_s *stree = sdesc->static_tree;
    const s32 *extra = (const s32 *)sdesc->extra_bits;
    s32 base = sdesc->extra_base;
    s32 max_length = sdesc->max_length;
    s32 h;
    s32 n;
    s32 m;
    s32 bits;
    s32 xbits;
    u16 f;
    s32 overflow = 0;

    for (bits = 0; bits <= MAX_BITS; bits++)
        s->bl_count[bits] = 0;

    ct_len(tree[s->heap[s->heap_max]]) = 0;

    for (h = s->heap_max + 1; h < HEAP_SIZE; h++) {
        n = s->heap[h];
        bits = ct_len(tree[ct_len(tree[n])]) + 1;
        if (bits > max_length)
            bits = max_length, overflow++;
        ct_len(tree[n]) = (u16)bits;
        if (n > max_code)
            continue;
        s->bl_count[bits]++;
        xbits = 0;
        if (n >= base)
            xbits = extra[n - base];
        f = tree[n].freq;
        s->opt_len += f * (u32)(bits + xbits);
        if (stree)
            s->static_len += f * (u32)(ct_len(stree[n]) + xbits);
    }
    if (overflow == 0)
        return;

    do {
        bits = max_length - 1;
        while (s->bl_count[bits] == 0)
            bits--;
        s->bl_count[bits]--;
        s->bl_count[bits + 1] = (u16)(s->bl_count[bits + 1] + 2);
        s->bl_count[max_length]--;
        overflow = overflow - 2;
    } while (overflow > 0);

    for (bits = max_length; bits != 0; bits--) {
        n = s->bl_count[bits];
        while (n != 0) {
            m = s->heap[--h];
            if (m > max_code)
                continue;
            if (ct_len(tree[m]) != (u32)bits) {
                s->opt_len += (u32)((bits - ct_len(tree[m])) * tree[m].freq);
                ct_len(tree[m]) = (u16)bits;
            }
            n--;
        }
    }
}

PPRet pp_thunk_gen_bitlen(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);

    gen_bitlen(s, (tree_desc_s *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_gen_bitlen = { "gen_bitlen", 0x800A9054u, "ii", 'v', 32, pp_thunk_gen_bitlen, 'g' };
