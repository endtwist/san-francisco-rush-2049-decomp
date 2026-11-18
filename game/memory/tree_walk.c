/*
 * tree_walk — in-order traversal of a binary tree.
 *
 * Recurses into the node's first child (+0), calls fn(node, index), increments
 * the counter pointed to by count, then recurses into the second child (+4).
 * The first argument is passed down and not otherwise used.
 *
 * ROM: 0x80098574 (128 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_tree_walk(s32 arg0, u32 n, u32 count, u32 fn);

/* tree_walk @ 0x80098574 */
void pp_tree_walk(s32 arg0, u32 n, u32 count, u32 fn)
{
    {
        if (n != 0)
            {
                pp_tree_walk(arg0, LDR(heap_800992AC_960, n, child), count, fn);
                pp_call_v(fn, "ii", "indirect", 2, pp_ai(n), pp_ai((u32)pp_ld_s32(count)));
                pp_st_s32(count, pp_ld_s32(count) + 1);
                pp_tree_walk(arg0, LDR(heap_800992AC_960, n, next), count, fn);
            }
    }
}

PPRet pp_thunk_tree_walk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tree_walk((s32)a[0].v.i, a[1].v.i, a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_tree_walk = { "tree_walk", 0x80098574u, "iiii", 'v', 32, pp_thunk_tree_walk, 'g' };
