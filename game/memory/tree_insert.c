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
 * Native: the nodes are heap_800992AC_960 objects with typed child and next pointers and the link `pp` is a pointer to a typed link; the tree root word (snd_priority_tree_80143F60.root) is still a u32 in the model, so the thunk presents it as a typed link and writes it back. The one tree that is built (the sound priority tree) orders its nodes with snd_priority_cmp, which is called directly; the thunk refuses a tree with another comparator. Under the harness the comparison is replayed from the recording (NAT_CALL).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"

void pp_tree_insert(unk_80143F58_t *t, heap_800992AC_960 **pp, heap_800992AC_960 *n);
extern s32 pp_snd_priority_cmp(heap_800992AC_960 *arg0, heap_800992AC_960 *arg1);

/* the ROM address of the comparator the tree header holds (boot_gfx stores it): the replay and the thunk's check of the header only */
static const u32 SND_PRIORITY_CMP_ROM = 0x8009539Cu;

/* Inserts node n below the link `*pp` of the tree t: descends to the first empty link by the order of snd_priority_cmp (called with n and the node met; negative = first child, else second child),
 * stores n there as a leaf (both links cleared) and counts it in t->count. */
void pp_tree_insert(unk_80143F58_t *t, heap_800992AC_960 **pp, heap_800992AC_960 *n)
{
    while (1) {
        s32 order;

        if (*pp == NULL) {
            *pp = n;
            n->child = NULL;
            (*pp)->next = NULL;
            t->count = t->count + 1;
            return;
        }
        NAT_CALL(order = (s32)pp_call_i(SND_PRIORITY_CMP_ROM, "ii", "indirect", 2, pp_ai(nat_map_n64(n)), pp_ai(nat_map_n64(*pp))), order = pp_snd_priority_cmp(n, *pp));
        if (order < 0)
            pp = &(*pp)->child;
        else
            pp = &(*pp)->next;
    }
}

PPRet pp_thunk_tree_insert(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    heap_800992AC_960 *root = NULL, **slot;
    int root_slot = a[1].v.i == 0x80143F60u;   /* the root word is a u32 in the model: marshal it as a typed link */
    unk_80143F58_t *t = (unk_80143F58_t *)nat_ptr(a[0].v.i);
    if (t->cmp != SND_PRIORITY_CMP_ROM)
        pp_fault("tree_insert: the comparator is not snd_priority_cmp", t->cmp);
    if (root_slot) {
        if (snd_priority_tree_80143F60.root != 0)
            root = (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, snd_priority_tree_80143F60.root);
        slot = &root;
    } else
        slot = (heap_800992AC_960 **)nat_ptr(a[1].v.i);
    pp_tree_insert(t, slot, (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, a[2].v.i));
    if (root_slot)
        snd_priority_tree_80143F60.root = root != NULL ? nat_map_n64(root) : 0;
    return r;
}
const PPPortInfo pp_info_tree_insert = { "tree_insert", 0x80098620u, "iii", 'v', 32, pp_thunk_tree_insert, 'g' };
