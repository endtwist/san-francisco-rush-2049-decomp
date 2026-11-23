/*
 * tree_insert — inserts a node into a binary tree.
 *
 * The tree header holds a compare function and a node count; nodes have child (left) and next
 * (right) pointers. Starting from the link `pp`, it follows child when the compare function says
 * the new node is less than the node there (negative result) and next otherwise, until it reaches an
 * empty link. It stores the node there with both links cleared and increments the count. Equal nodes
 * go to the right. The one tree that is built (the sound priority tree) orders its nodes with
 * snd_priority_cmp, which is called directly (the tree header's comparator word is not read: no other
 * comparator exists).
 *
 * ROM: 0x80098620 (144 bytes)
 */
#include "native/types.h"

void pp_tree_insert(SndPriorityTree *t, SndPriorityNode **pp, SndPriorityNode *n);
extern s32 pp_snd_priority_cmp(SndPriorityNode *arg0, SndPriorityNode *arg1);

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
