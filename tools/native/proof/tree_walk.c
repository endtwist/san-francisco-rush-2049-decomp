/*
 * tree_walk -- in-order traversal of a binary tree (native version, scratch proof of tools/native/diffcheck).
 *
 * Recurses into the node's first child, calls fn(node, index), increments the counter pointed to by count, then
 * recurses into the second child. The first argument is passed down and not otherwise used.
 *
 * ROM: 0x80098574 (128 bytes)
 */
#include "pp_rt.h"
#include "native/native_state.h"

void tree_walk(s32 arg0, NTreeNode *n, s32 *count, u32 fn);

void tree_walk(s32 arg0, NTreeNode *n, s32 *count, u32 fn)
{
    if (n != NULL) {
        tree_walk(arg0, n->child, count, fn);
        pp_call_v(fn, "ii", "indirect", 2, pp_ai(n_tree_node_addr(n)), pp_ai((u32)*count));
        *count = *count + 1;
        tree_walk(arg0, n->next, count, fn);
    }
}

PPRet pp_thunk_tree_walk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    tree_walk((s32)a[0].v.i, n_tree_node(a[1].v.i), n_cell_s32(a[2].v.i), a[3].v.i);
    return r;
}
const PPPortInfo pp_info_tree_walk = { "tree_walk", 0x80098574u, "iiii", 'v', 32, pp_thunk_tree_walk, 'g' };
