/*
 * pqdownheap — zlib pqdownheap: sift a node down the Huffman priority heap.
 *
 * Restores the min-heap property of the deflate state's heap[] below index
 * k. Nodes are ordered by tree frequency, with ties broken by the smaller
 * depth[]; the node originally at k is moved down until it is not larger
 * than its smaller child.
 *
 * ROM: 0x800A928C (260 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "deflate_native.h"
#include "native/nat.h"

void pqdownheap(internal_state *s, ct_data_s *tree, s32 k);

/* zlib's smaller(): node n orders before node m by frequency, then by depth */
static int smaller(const internal_state *s, const ct_data_s *tree, s32 n, s32 m)
{
    return tree[n].freq < tree[m].freq || (tree[n].freq == tree[m].freq && s->depth[n] <= s->depth[m]);
}

/* pqdownheap @ 0x800A928C */
void pqdownheap(internal_state *s, ct_data_s *tree, s32 k)
{
    s32 v = s->heap[k];
    s32 j = k << 1;

    while (j <= s->heap_len) {
        if (j < s->heap_len && smaller(s, tree, s->heap[j + 1], s->heap[j]))
            j++;
        if (smaller(s, tree, v, s->heap[j]))
            break;
        s->heap[k] = s->heap[j];
        k = j;
        j = j << 1;
    }
    s->heap[k] = v;
}

PPRet pp_thunk_pqdownheap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pqdownheap((internal_state *)nat_obj_at(NAT_SID_internal_state, a[0].v.i), (ct_data_s *)nat_ptr(a[1].v.i), (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_pqdownheap = { "pqdownheap", 0x800A928Cu, "iii", 'v', 32, pp_thunk_pqdownheap, 'g' };
