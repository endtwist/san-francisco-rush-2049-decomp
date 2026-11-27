/*
 * tree_walk -- in-order traversal of a binary tree, converted to native C (the worked example of plans/native-conversion.md;
 * a scratch proof of tools/native/diffcheck, never part of game/).
 *
 * Recurses into the node's first child, calls fn(node, index), increments the counter pointed to by count, then
 * recurses into the second child. The first argument is passed down and not otherwise used.
 * Native types: the node is the SndPriorityNode record of game/native/types.h (typed child and next pointers); the counter is a
 * plain s32 the caller owns; the callback is a function pointer that takes the node.
 *
 * ROM: 0x80098574 (128 bytes)
 */
#include "native/types.h"

typedef void (*TreeWalkFn)(SndPriorityNode *node, s32 index);

void tree_walk(s32 arg0, SndPriorityNode *n, s32 *count, TreeWalkFn fn);

void tree_walk(s32 arg0, SndPriorityNode *n, s32 *count, TreeWalkFn fn)
{
    if (n != NULL) {
        tree_walk(arg0, n->child, count, fn);
        fn(n, *count);
        *count = *count + 1;
        tree_walk(arg0, n->next, count, fn);
    }
}
