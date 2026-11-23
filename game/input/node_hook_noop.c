/*
 * node_hook_noop — empty hook that takes a node and does nothing.
 *
 * The ROM body is just `jr ra; nop`; the C version states the empty body explicitly. Callers
 * (snd_listener_vectors_set, the sound-listener free path) pass a node pointer and ignore the result.
 *
 * ROM: 0x800D52CC (8 bytes)
 */
#include "pp_rt.h"

void pp_node_hook_noop(const void *node);

void pp_node_hook_noop(const void *node)
{
    (void)node;   /* ROM node_hook_noop: jr ra; nop -- no load, no store, v0 untouched */
}
