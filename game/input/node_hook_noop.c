/*
 * node_hook_noop — empty hook that takes a node and does nothing.
 *
 * The ROM body is just `jr ra; nop`; the C version states the empty body explicitly. Callers
 * (snd_listener_vectors_set, the sound-listener free path) pass a node pointer and ignore the result.
 *
 * ROM: 0x800D52CC (8 bytes)
 */
#include "pp_rt.h"

void pp_node_hook_noop(u32 node);

void pp_node_hook_noop(u32 node)
{
    (void)node;   /* ROM 0x800D52CC: jr ra; nop -- no load, no store, v0 untouched */
}

PPRet pp_thunk_node_hook_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_node_hook_noop(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_node_hook_noop = { "node_hook_noop", 0x800D52CCu, "i", 'v', 32, pp_thunk_node_hook_noop, 'o' };
