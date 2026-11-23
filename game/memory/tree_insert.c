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
 * Native: the nodes are SndPriorityNode objects with typed child and next pointers and the link `pp` is a pointer to a typed link; the tree root (priority_tree.root) is a typed link of the model. The one tree that is built (the sound priority tree) orders its nodes with snd_priority_cmp, which is called directly (the tree header's comparator word is not read: no other comparator exists).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_snd.h"

void pp_tree_insert(SndPriorityTree *t, SndPriorityNode **pp, SndPriorityNode *n);
extern s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1);

/* Inserts node n below the link `*pp` of the tree t: descends to the first empty link by the order of snd_priority_cmp (called with n and the node met; negative = first child, else second child),
 * stores n there as a leaf (both links cleared) and counts it in t->count. */
void pp_tree_insert(SndPriorityTree *t, SndPriorityNode **pp, SndPriorityNode *n)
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
        order = pp_snd_priority_cmp(n, *pp);
        if (order < 0)
            pp = &(*pp)->child;
        else
            pp = &(*pp)->next;
    }
}
