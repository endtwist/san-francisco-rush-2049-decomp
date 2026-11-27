/*
 * pp_tree_insert -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The tree header is the global priority_tree, the link slot the member of a node object (or the tree's root) at the address the call names, and the new
 * node a native object made at its address: the comparator reads the sound node behind both nodes through typed pointers, so every node is an object
 * (the nodes of the tree are made through priority_tree.root, dc-objects in tools/native/dc_headers.tsv).
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

void pp_tree_insert(SndPriorityTree *t, SndPriorityNode **pp, SndPriorityNode *n);

static PPRet dc_thunk_pp_tree_insert(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    pp_tree_insert((SndPriorityTree *)nat_map_host(a[0].v.i), (SndPriorityNode **)nat_map_host(a[1].v.i),
                   a[2].v.i ? (SndPriorityNode *)nat_obj_at(NAT_SID_SndPriorityNode, a[2].v.i) : NULL);
    return r;
}
const PPPortInfo dc_info_pp_tree_insert = { "tree_insert", 0x80098620u, "iii", 'v', 32, dc_thunk_pp_tree_insert, 'g' };
