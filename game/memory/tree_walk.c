/*
 * tree_walk — in-order traversal of a binary tree.
 *
 * Recurses into the node's first child (+0), calls fn(node, index), increments
 * the counter pointed to by count, then recurses into the second child (+4).
 * The first argument is passed down and not otherwise used.
 *
 * ROM: 0x80098574 (128 bytes)
 * Native: the nodes are heap_800992AC_960 objects with typed child and next pointers; the counter is an s32 the caller owns; the callback is a function pointer
 * (the one caller walks the sound priority tree with snd_voice_rank_apply). Under the harness the callback is replayed from the recording by its address (NAT_CALL).
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_stage.h"

typedef void (*TreeWalkFn)(heap_800992AC_960 *node, s32 index);

void pp_tree_walk(s32 arg0, heap_800992AC_960 *n, s32 *count, TreeWalkFn fn);
extern void pp_snd_voice_rank_apply(heap_800992AC_960 *v, s32 dist);

/* the ROM address of the callback, for the replay of the recorded call under the harness */
static u32 walk_fn_rom(TreeWalkFn fn)
{
    return fn == pp_snd_voice_rank_apply ? 0x800951E0u : 0;
}

/* In-order walk of the tree below n: the first child, then fn(node, index) with the running index `*count`, which is incremented, then the second child. arg0 is passed down and otherwise unused. */
void pp_tree_walk(s32 arg0, heap_800992AC_960 *n, s32 *count, TreeWalkFn fn)
{
    if (n != NULL) {
        pp_tree_walk(arg0, n->child, count, fn);
        NAT_CALL(pp_call_v(walk_fn_rom(fn), "ii", "indirect", 2, pp_ai(nat_map_n64(n)), pp_ai((u32)*count)), fn(n, *count));
        *count = *count + 1;
        pp_tree_walk(arg0, n->next, count, fn);
    }
}

PPRet pp_thunk_tree_walk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    if (a[3].v.i != 0x800951E0u)
        pp_fault("tree_walk: the callback is not snd_voice_rank_apply", a[3].v.i);
    pp_tree_walk((s32)a[0].v.i, a[1].v.i ? (heap_800992AC_960 *)nat_obj_at(NAT_SID_heap_800992AC_960, a[1].v.i) : NULL, (s32 *)nat_ptr(a[2].v.i),
                 pp_snd_voice_rank_apply);
    return r;
}
const PPPortInfo pp_info_tree_walk = { "tree_walk", 0x80098574u, "iiii", 'v', 32, pp_thunk_tree_walk, 'g' };
