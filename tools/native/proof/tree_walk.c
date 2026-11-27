/*
 * tree_walk -- in-order traversal of a binary tree, converted to native C (the worked example of plans/native-conversion.md;
 * a scratch proof of tools/native/diffcheck, never part of game/).
 *
 * Recurses into the node's first child, calls fn(node, index), increments the counter pointed to by count, then
 * recurses into the second child. The first argument is passed down and not otherwise used.
 * Native types: the node is the record type heap_800992AC_960 of game/native/types.h (typed child and next pointers); the
 * counter is a plain s32 the caller owns. The callback goes on through pp_call_v and gets the node's N64 address from the map.
 *
 * ROM: 0x80098574 (128 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

void tree_walk(s32 arg0, SndPriorityNode *n, s32 *count, u32 fn);

void tree_walk(s32 arg0, SndPriorityNode *n, s32 *count, u32 fn)
{
    if (n != NULL) {
        tree_walk(arg0, n->child, count, fn);
        pp_call_v(fn, "ii", "indirect", 2, pp_ai(nat_map_n64(n)), pp_ai((u32)*count));
        *count = *count + 1;
        tree_walk(arg0, n->next, count, fn);
    }
}

PPRet pp_thunk_tree_walk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    tree_walk((s32)a[0].v.i, a[1].v.i ? (SndPriorityNode *)nat_obj_at(NAT_SID_SndPriorityNode, a[1].v.i) : NULL, (s32 *)nat_ptr(a[2].v.i), a[3].v.i);
    return r;
}
const PPPortInfo pp_info_tree_walk = { "tree_walk", 0x80098574u, "iiii", 'v', 32, pp_thunk_tree_walk, 'g' };
