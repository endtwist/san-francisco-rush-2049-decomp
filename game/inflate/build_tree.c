/*
 * build_tree — zlib build_tree: builds one Huffman tree.
 *
 * Library: zlib build_tree (trees.c).
 *
 * Puts the symbols with a non-zero frequency on the heap (forcing at least
 * two codes), orders it with pqdownheap, merges the two least frequent nodes
 * until one remains, then derives the code lengths (gen_bitlen) and the
 * canonical codes (gen_codes). Stores max_code in the tree descriptor.
 *
 * ROM: 0x800A9390 (1,336 bytes)
 *
 * dc-direct: 0x800A928C=inflate/pqdownheap.c, 0x800A9054=inflate/gen_bitlen.c, 0x800A8F64=inflate/gen_codes.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "deflate_native.h"

void build_tree(internal_state *s, tree_desc_s *desc);
void pqdownheap(internal_state *s, ct_data_s *tree, s32 k);
void gen_bitlen(internal_state *s, tree_desc_s *desc);
void gen_codes(ct_data_s *tree, s32 max_code, const u16 *bl_count);

/* build_tree @ 0x800A9390 */
void build_tree(internal_state *s, tree_desc_s *desc)
{
    ct_data_s *tree = desc->dyn_tree;
    const ct_data_s *stree = ((const static_tree_desc_s *)desc->stat_desc)->static_tree;
    s32 elems = ((const static_tree_desc_s *)desc->stat_desc)->elems;
    s32 n;
    s32 m;
    s32 max_code = -1;
    s32 node;

    s->heap_len = 0, s->heap_max = HEAP_SIZE;

    for (n = 0; n < elems; n++) {
        if (tree[n].freq != 0) {
            s->heap[++s->heap_len] = max_code = n;
            s->depth[n] = 0;
        } else {
            ct_len(tree[n]) = 0;
        }
    }

    while (s->heap_len < 2) {
        node = s->heap[++s->heap_len] = (max_code < 2 ? ++max_code : 0);
        tree[node].freq = 1;
        s->depth[node] = 0;
        s->opt_len--;
        if (stree)
            s->static_len -= ct_len(stree[node]);
    }
    desc->max_code = max_code;

    for (n = s->heap_len / 2; n >= 1; n--)
        pqdownheap(s, tree, n);

    node = elems;
    do {
        n = s->heap[1];
        s->heap[1] = s->heap[s->heap_len--];
        pqdownheap(s, tree, 1);
        m = s->heap[1];

        s->heap[--s->heap_max] = n;
        s->heap[--s->heap_max] = m;

        tree[node].freq = (u16)(tree[n].freq + tree[m].freq);
        s->depth[node] = (u8)((s->depth[n] >= s->depth[m] ? (s32)s->depth[n] : (s32)s->depth[m]) + 1);
        ct_len(tree[n]) = ct_len(tree[m]) = (u16)node;
        s->heap[1] = node++;
        pqdownheap(s, tree, 1);
    } while (s->heap_len >= 2);

    s->heap[--s->heap_max] = s->heap[1];

    gen_bitlen(s, desc);
    gen_codes(tree, max_code, s->bl_count);
}

PPRet pp_thunk_build_tree(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    internal_state *s = (internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i);

    build_tree(s, (tree_desc_s *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_build_tree = { "build_tree", 0x800A9390u, "ii", 'v', 32, pp_thunk_build_tree, 'g' };
