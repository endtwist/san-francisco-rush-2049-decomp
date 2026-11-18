/*
 * tree_insert — inserts a node into a binary tree.
 *
 * The tree header holds a compare function (+0) and a node count (+4); nodes
 * have left (+0) and right (+4) pointers. Starting from the link slot pp, it
 * follows left when the compare function says the new node is less than the
 * node there (negative result) and right otherwise, until it reaches an empty
 * slot. It stores the node there with both children cleared and increments the
 * count. Equal nodes go to the right.
 *
 * ROM: 0x80098620 (144 bytes)
 */
#include "pp_rt.h"
#include "records.h"

void pp_tree_insert(u32 t, u32 pp, u32 n);

/* tree_insert @ 0x80098620 */
void pp_tree_insert(u32 t, u32 pp, u32 n)
{
    {
        while (1)
            {
                if (pp_ld_u32(pp) == 0)
                    {
                        pp_st_u32(pp, n);
                        STR(heap_800992AC_960, n, child, 0);
                        pp_st_u32(pp_ld_u32(pp) + 4 /*Node.right*/, 0);
                        STR(unk_80143F58, t, count, LDR(unk_80143F58, t, count) + 1);
                        return;
                    }
                if ((s32)pp_call_i(LDR(unk_80143F58, t, cmp), "ii", "indirect", 2, pp_ai(n), pp_ai(pp_ld_u32(pp))) < 0)
                    {
                        pp = pp_ld_u32(pp) + 0 /*Node.left*/;
                    }
                else
                    {
                        pp = pp_ld_u32(pp) + 4 /*Node.right*/;
                    }
            }
    }
}

PPRet pp_thunk_tree_insert(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_tree_insert(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_tree_insert = { "tree_insert", 0x80098620u, "iii", 'v', 32, pp_thunk_tree_insert, 'g' };
