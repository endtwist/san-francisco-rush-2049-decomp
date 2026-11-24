/*
 * tree_walk — in-order traversal of a binary tree.
 *
 * Recurses into the node's first child, calls fn(node, index), increments the counter pointed to by
 * count, then recurses into the second child. The first argument is passed down and not otherwise
 * used. The nodes are SndPriorityNode objects; the counter is an s32 the caller owns; the callback is
 * a function pointer (the one caller walks the sound priority tree with snd_voice_rank_apply).
 *
 * ROM: 0x80098574 (128 bytes)
 */
#include "native/types.h"

typedef void (*TreeWalkFn)(SndPriorityNode *node, s32 index);

void pp_tree_walk(s32 context, SndPriorityNode *n, s32 *count, TreeWalkFn fn);
extern void pp_snd_voice_rank_apply(SndPriorityNode *v, s32 dist);

void pp_tree_walk(s32 context, SndPriorityNode *n, s32 *count, TreeWalkFn fn)
{
    if (n != NULL) {
        pp_tree_walk(context, n->child, count, fn);
        fn(n, *count);
        *count = *count + 1;
        pp_tree_walk(context, n->next, count, fn);
    }
}
