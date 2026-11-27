/*
 * pp_tree_walk -- hand entry of the harness (tools/native/harness/entries/README).
 *
 * The one caller walks the sound priority tree with snd_voice_rank_apply: the callback word names that function, which the entry hands over as the real
 * function (dc-direct in tools/native/dc_headers.tsv). The nodes are native objects made at their addresses, the counter is the caller's word.
 */
#include "native/types.h"
#include "native/nat.h"
#include "../tools/native/harness/nat_ser.h"

void pp_tree_walk(s32 context, SndPriorityNode *n, s32 *count, void (*fn)(SndPriorityNode *node, s32 index));
extern void snd_voice_rank_apply(SndPriorityNode *v, s32 dist);

static PPRet dc_thunk_pp_tree_walk(const PPArg *a)
{
    PPRet r;

    memset(&r, 0, sizeof r);
    if (a[3].v.i != 0x800951E0u)
        pp_fault("tree_walk: the callback is not snd_voice_rank_apply", a[3].v.i);
    pp_tree_walk((s32)a[0].v.i, a[1].v.i ? (SndPriorityNode *)nat_obj_at(NAT_SID_SndPriorityNode, a[1].v.i) : NULL, (s32 *)nat_ptr(a[2].v.i),
                 snd_voice_rank_apply);
    return r;
}
const PPPortInfo dc_info_pp_tree_walk = { "tree_walk", 0x80098574u, "iiii", 'v', 32, dc_thunk_pp_tree_walk, 'g' };
